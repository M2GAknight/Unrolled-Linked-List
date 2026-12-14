#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>
#include <algorithm>
#include <iostream>
#include "BlockList.h"
using std::cin;
using std::cout;
using std::endl;
int main()
{
    int n;
    cin >> n;
    BlockList L("M2GA");
    for (int i = 1; i <= n; i++)
    {
        string s;
        cin >> s;
        if (s == "insert")
        {
            Record x{};
            cin>>x.index>>x.value;
            L.insert(x);
        }
        else if (s == "delete")
        {
            Record x{};
            cin>>x.index>>x.value;
            L.erase(x);
        }
        else
        {
            char index[68]={0};
            cin>>index;
            vector<int>ans=L.find(index);
            if(ans.empty()) cout<<"null";
            else for(auto x:ans) cout<<x<<" ";
            cout<<endl;
        }
    }
}