#include "BlockList.h"

BlockList::BlockList(string FN)
{
    file_name = FN;
    file.open(file_name, ios::in | ios::out | ios::binary);
    if (!file.is_open())
    {
        file.clear();
        file.open(file_name, ios::out | ios::binary);
        file.close();
        file.open(file_name, ios::in | ios::out | ios::binary);
    }
    file.seekg(0, ios::end);
    streamoff sz = file.tellg();
    file.seekg(0);
    if (sz == 0)
    {
        initHead();
        perBlock = (4096 - 84) / recordSize;
    }
    else
    {

        char tmp[4096] = {0};
        file.read(tmp, 4096);
        memcpy(&headBlock, tmp + 0, 4);
        memcpy(&tailBlock, tmp + 4, 4);
        memcpy(&freeHead, tmp + 8, 4);
        memcpy(&blockCount, tmp + 12, 4);
        memcpy(&recordSize, tmp + 16, 4);
        perBlock = (4096 - 84) / recordSize;
        rebuildIndex();
    }
}

void BlockList::initHead()
{
    headBlock = tailBlock = freeHead = 0;
    blockCount = 1;
    recordSize = 72;
    char tmp[4096] = {0};
    memcpy(tmp + 0, &headBlock, 4);
    memcpy(tmp + 4, &tailBlock, 4);
    memcpy(tmp + 8, &freeHead, 4);
    memcpy(tmp + 12, &blockCount, 4);
    memcpy(tmp + 16, &recordSize, 4);
    file.seekp(0);
    file.write(tmp, 4096);
}

void BlockList::readBlock(int num, char *buf)
{
    file.seekg((streamoff)(num) * 4096);
    file.read(buf, 4096);
}

void BlockList::writeBlock(int num, char *buf)
{
    file.seekp((streamoff)(num) * 4096);
    file.write(buf, 4096);
}

int BlockList::getinfo(int num, field x)
{
    file.seekg((streamoff)num * 4096 + x);
    int ans;
    file.read((char *)(&ans), sizeof(int));
    return ans;
}

void BlockList::writeinfo(int num, field x, int u)
{
    file.seekp((streamoff)num * 4096 + x);
    file.write((char *)(&u), sizeof(int));
}

int BlockList::getnewBlock()
{
    char buf[4096] = {0};
    int nb;
    if (freeHead == 0)
    {
        nb = blockCount++;
    }
    else
    {
        nb = freeHead;
        freeHead = getinfo(nb, Next);
    }
    writeBlock(nb, buf);
    saveHead();
    return nb;
}

void BlockList::saveHead()
{
    char tmp[4096] = {0};
    memcpy(tmp + 0, &headBlock, 4);
    memcpy(tmp + 4, &tailBlock, 4);
    memcpy(tmp + 8, &freeHead, 4);
    memcpy(tmp + 12, &blockCount, 4);
    memcpy(tmp + 16, &recordSize, 4);
    file.seekp(0);
    file.write(tmp, 4096);
}

Record BlockList::getRecord(int num, int kth)
{
    char buf[4096] = {0};
    readBlock(num, buf);
    Record ans;
    memcpy(&ans, buf + 84 + kth * 72, sizeof(Record));
    return ans;
}

void BlockList::setRecord(int num, int kth, Record r)
{
    char buf[4096] = {0};
    readBlock(num, buf);
    memcpy(buf + 84 + kth * 72, &r, sizeof(Record));
    writeBlock(num, buf);
}

void BlockList::indexSet(char *buf, int page, bool pd) // pd=1的模式代表强制覆盖
{
    int count = 0;
    memcpy(&count, buf + 8, sizeof(int));
    if (count == 0)
        return;
    int lenth = 0;
    memcpy(&lenth, buf + 12, sizeof(int));
    string s = string(buf + 16, lenth);
    int value;
    memcpy(&value, buf + 84 + 68, sizeof(int));
    auto it = Index.find(std::make_pair(s, value));
    if (it == Index.end() || pd)
    {
        Index[std::make_pair(s, value)] = page;
    }
}

void BlockList::indexDrop(char *buf, int page)
{
    int lenth = 0;
    memcpy(&lenth, buf + 12, sizeof(int));
    string s = string(buf + 16, lenth);
    int value;
    memcpy(&value, buf + 84 + 68, sizeof(int));

    auto it = Index.find(std::make_pair(s, value));
    if (it != Index.end() && (*it).second == page)
        Index.erase(it);
}

void BlockList::rebuildIndex()
{
    Index.clear();
    int cur = headBlock;
    while (cur != 0)
    {
        char buf[4096] = {0};
        readBlock(cur, buf);
        indexSet(buf, cur, 0);
        memcpy(&cur, buf, 4);
    }
}

vector<int> BlockList::find(char *index)
{
    vector<int> ans;
    string k(index);
    int cur;
    auto it = Index.lower_bound(make_pair(k, INT_MIN));
    cur = (it == Index.begin()) ? headBlock : (--it)->second;
    while (cur != 0)
    {
        char buf[4096] = {0};
        readBlock(cur, buf);
        int _next;
        int _count;
        memcpy(&_next, buf + 0, 4);
        memcpy(&_count, buf + 8, 4);
        for (int i = 0; i <= _count - 1; i++)
        {
            Record r;
            memcpy(&r, buf + 84 + i * 72, 72);
            int c = strcmp(r.index, index);
            if (c > 0)
                return ans;
            if (c == 0)
                ans.push_back(r.value);
        }
        cur = _next;
    }
    return ans;
}

void BlockList::insert(Record r)
{
    int nb;
    if (headBlock == 0)
    {
        nb = getnewBlock();
        headBlock = tailBlock = nb;
        saveHead();
        char buf[4096] = {0};
        readBlock(nb, buf);
        fillFirst(buf, r.index);

        writeBlock(nb, buf);
        writeinfo(nb, Count, getinfo(nb, Count) + 1);
        setRecord(nb, 0, r);
        readBlock(nb, buf);
        indexSet(buf, nb, 0);
    }
    else
    {
        string k(r.index);
        auto it = Index.lower_bound(make_pair(k, INT_MIN));
        int cur = (it == Index.begin()) ? headBlock : (--it)->second;
        while (cur != 0)
        {
            char buf[4096] = {0};
            readBlock(cur, buf);
            int _next;
            int _count;
            memcpy(&_next, buf + 0, 4);
            memcpy(&_count, buf + 8, 4);
            for (int i = 0; i <= _count - 1; i++)
            {
                Record x;
                memcpy(&x, buf + 84 + i * 72, 72);
                int c = strcmp(r.index, x.index);
                if (c < 0 || c == 0 && r.value < x.value)
                {
                    if (i == 0)
                        indexDrop(buf, cur);
                    if (_count == perBlock)
                    {
                        int nb2 = splitBlock(cur);
                        int mid = _count / 2;
                        if (i >= mid)
                        {
                            cur = nb2;
                            i -= mid;
                        }
                        readBlock(cur, buf);
                        memcpy(&_count, buf + 8, 4);
                    }
                    memmove(buf + 84 + (i + 1) * 72, buf + 84 + i * 72, (_count - i) * 72);
                    memcpy(buf + 84 + i * 72, &r, 72);
                    _count++;
                    memcpy(buf + 8, &_count, sizeof(int));
                    if (i == 0)
                    {
                        fillFirst(buf, r.index);
                        indexSet(buf, cur, true);
                    }

                    writeBlock(cur, buf);
                    return;
                }
            }
            cur = _next;
        }
        char buf[4096] = {0};
        readBlock(tailBlock, buf);
        int _count;
        memcpy(&_count, buf + 8, 4);
        if (_count == perBlock)
        {
            splitBlock(tailBlock);
            readBlock(tailBlock, buf);
            memcpy(&_count, buf + 8, 4);
        }
        memcpy(buf + 84 + _count * 72, &r, 72);
        _count++;
        memcpy(buf + 8, &_count, sizeof(int));
        writeBlock(tailBlock, buf);
        return;
    }
}

int BlockList::splitBlock(int no)
{
    int nw = getnewBlock();
    char buf[4096] = {0};
    char nbuf[4096] = {0};
    readBlock(no, buf);
    int _count, _next;
    memcpy(&_count, buf + 8, 4);
    memcpy(&_next, buf, 4);
    int mid = _count / 2;
    memcpy(nbuf + 84, buf + 84 + mid * 72, (_count - mid) * 72);
    Record r;
    memcpy(&r, nbuf + 84, 72);
    fillFirst(nbuf, r.index);
    int _ncount = _count - mid;
    int nprev = no;
    int nnext = _next;
    _count = mid;
    int tmp = _next;
    _next = nw;
    memcpy(buf + 8, &_count, 4);
    memcpy(buf, &_next, 4);
    memcpy(nbuf + 8, &_ncount, 4);
    memcpy(nbuf, &nnext, 4);
    memcpy(nbuf + 4, &nprev, 4);
    writeBlock(nw, nbuf);
    indexSet(nbuf, nw, 0);
    writeBlock(no, buf);
    if (tmp != 0)
        writeinfo(tmp, Prev, nw);
    if (no == tailBlock)
    {
        tailBlock = nw;
        saveHead();
    }
    return nw;
}

void BlockList::fillFirst(char *buf, char *s)
{
    int len = strlen(s);
    len = min(len, 68);
    memcpy(buf + 12, &len, 4);
    memset(buf + 16, 0, 68);
    memcpy(buf + 16, s, len);
}

void BlockList::unlink(int no)
{
    int prev = getinfo(no, Prev), next = getinfo(no, Next);
    if (prev != 0)
    {
        writeinfo(prev, Next, next);
    }
    else
        headBlock = next;
    if (next != 0)
        writeinfo(next, Prev, prev);
    else
        tailBlock = prev;
}

void BlockList::freeBlock(int no)
{
    writeinfo(no, Next, freeHead);
    freeHead = no;
    saveHead();
}

void BlockList::erase(Record r)
{
    string k(r.index);
    auto it = Index.lower_bound(make_pair(k, INT_MIN));
    int cur = (it == Index.begin()) ? headBlock : (--it)->second;
    while (cur != 0)
    {
        char buf[4096] = {0};
        readBlock(cur, buf);
        int _next;
        int _count;
        memcpy(&_next, buf + 0, 4);
        memcpy(&_count, buf + 8, 4);
        for (int i = 0; i <= _count - 1; i++)
        {
            Record x;
            memcpy(&x, buf + 84 + i * 72, 72);
            int c = strcmp(r.index, x.index);
            if (c == 0 && r.value == x.value)
            {
                if (i == 0)
                    indexDrop(buf, cur);
                memmove(buf + 84 + i * 72, buf + 84 + (i + 1) * 72, (_count - i - 1) * 72);
                _count--;
                memcpy(buf + 8, &_count, sizeof(int));

                if (_count == 0)
                {
                    unlink(cur);
                    freeBlock(cur);
                    return;
                }
                else if (i == 0)
                {
                    fillFirst(buf, buf + 84);
                    indexSet(buf, cur, true);
                }
                writeBlock(cur, buf);
                return;
            }
        }
        cur = _next;
    }
}
