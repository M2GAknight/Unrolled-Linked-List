#pragma once
#include <fstream>
#include <string>
#include <map>
#include <cstring>
#include <vector>
#include <climits>
#include <algorithm>
using std::fstream;
using std::ios;
using std::map;
using std::memcpy;
using std::min;
using std::streamoff;
using std::string;
using std::pair;
using std::vector;
class Record
{
public:
    char index[68];
    int value;
};
class BlockList
{
private:
    enum field
    {
        Next = 0,
        Prev = 4,
        Count = 8,
        Idxlen = 12
    };
    fstream file;
    string file_name;
    map<pair<string,int>,int>Index;
    int perBlock;
    int headBlock, tailBlock, freeHead, blockCount, recordSize;
    void initHead();
    void readBlock(int num, char *buf);
    void writeBlock(int num, char *buf);
    int getinfo(int num, field x);
    void writeinfo(int num, field x, int u);
    int getnewBlock();
    void saveHead();
    int splitBlock(int no);
    void fillFirst(char *buf, char *s);
    void unlink(int no);
    void freeBlock(int no);
    void setRecord(int num, int kth, Record r);
    void indexSet(char* buf,int page,bool pd);
    void indexDrop(char*  buf,int page);
    void rebuildIndex();

public:
    BlockList(string FN = "");
    Record getRecord(int num, int kth);
    vector<int> find(char *index);
    void insert(Record r);
    void erase(Record r);
};