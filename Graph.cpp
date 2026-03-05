#include "Graph.hpp"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <numeric>
#include <cctype>
#include <cstdlib>
#include <climits>
#include <cmath>
using namespace Gorder;
using namespace std;

// -------------------------- 构造函数/析构函数 --------------------------
Graph::Graph() {
    edgenum = 0;
    vsize = 0;
}

Graph::~Graph() {
    clear();
}

// -------------------------- 基础操作 --------------------------
void Graph::clear() {
    vsize = 0;
    edgenum = 0;
    name.clear();
    graph.clear();
    outedge.clear();
    inedge.clear();
}

string Graph::getFilename() {
    return name;
}

void Graph::setFilename(string name) {
    this->name.swap(name);
}

// -------------------------- 图读取（适配 soc-LiveJournal1.txt 格式） --------------------------
void Graph::readGraph(const string& fullname) {
    FILE* fp;
    fp = fopen(fullname.c_str(), "r");
    if (fp == NULL) {
        cout << "Fail to open " << fullname << endl;
        quit();
    }

    char line[40];
    int u, v;
    const char* str = NULL;
    
    vsize = 0;
    edgenum = 0;
    vector< pair<int, int> > edges;
    edges.reserve(70000000); // 预分配 7000 万边空间（适配 soc-LiveJournal1 规模）

    // 跳过注释行（以 # 开头的行）
    while (fgets(line, 40, fp)) {
        if (line[0] == '#') {
            continue;
        }
        break; // 遇到非注释行，开始解析边数据
    }

    // 解析边数据（包括刚才跳出循环的第一行非注释行）
    do {
        u = v = 0;
        str = line;
            // 跳过中间可能出现的注释/空行
            if (line[0] == '#') continue;
            // 解析 u 和 v，要求两者都存在数字
            const char* s_begin = str;
            bool has_u = false, has_v = false;
            // 解析 FromNodeId（u）
            while (isdigit(*str)) {
                has_u = true;
                u = u * 10 + (*str++ - '0');
            }
            // 跳过制表符或空格
            while (*str == '\t' || *str == ' ') {
                str++;
            }
            // 解析 ToNodeId（v）
            while (isdigit(*str)) {
                has_v = true;
                v = v * 10 + (*str++ - '0');
            }

            if (!has_u || !has_v) {
                // 非法行（无数字或仅一个数字），跳过，不计入边数
                continue;
            }

        // 保留自环边（若需过滤可在此处加条件）
        edgenum++;
        // 更新最大节点 ID（用于确定 vsize）
        if (u > vsize) vsize = u;
        if (v > vsize) vsize = v;
        edges.push_back(make_pair(u, v));
    } while (fgets(line, 40, fp)); // 继续读取后续边数据

    vsize++; // 节点 ID 从 0 开始，vsize 为最大 ID+1

    fclose(fp);
    cout << "Read graph: vertices=" << vsize << ", edges=" << edgenum << endl;

    // 初始化 graph 数组（存储每个节点的出度、入度、偏移量）
    graph.resize(vsize + 1);
    for (long long i = 0; i < edges.size(); i++) {
        graph[edges[i].first].outdegree++; // u 的出度+1
        graph[edges[i].second].indegree++; // v 的入度+1
    }

    // 计算每个节点的出边起始偏移量
    graph[0].outstart = 0;
    for (int i = 1; i < vsize; i++) {
        graph[i].outstart = graph[i-1].outstart + graph[i-1].outdegree;
    }
    graph[vsize].outstart = edgenum; // 最后一个节点的出边结束偏移量=总边数

    // 计算每个节点的入边起始偏移量
    graph[0].instart = 0;
    for (int i = 1; i < vsize; i++) {
        graph[i].instart = graph[i-1].instart + graph[i-1].indegree;
    }
    graph[vsize].instart = edgenum;

    // 按 u 升序、v 升序排序边（确保出边列表有序）
    sort(edges.begin(), edges.end(), [](const pair<int, int>& a, const pair<int, int>& b) {
        if (a.first != b.first) return a.first < b.first;
        return a.second < b.second;
    });

    // 填充出边列表 outedge
    outedge.resize(edgenum);
    for (long long i = 0; i < edges.size(); i++) {
        outedge[i] = edges[i].second;
    }

    // 释放临时边列表内存
    vector< pair<int, int> >().swap(edges);

    // 构建入边列表 inedge（LocalityScore 依赖）
    vector<int> inpos(vsize);
    for (int i = 0; i < vsize; i++) {
        inpos[i] = graph[i].instart;
    }
    inedge.resize(edgenum);
    for (int u = 0; u < vsize; u++) {
        for (int j = graph[u].outstart; j < graph[u].outstart + graph[u].outdegree; j++) {
            int v = outedge[j];
            inedge[inpos[v]] = u;
            inpos[v]++;
        }
    }

    cout << "Graph read completed!" << endl;
}

// -------------------------- 图转换 --------------------------
void Graph::Transform() {
    vector<int> order;
    RCMOrder(order);
    if (order.size() != vsize) {
        cout << "order.size()!=vsize" << endl;
        quit();
    }
    if (graph.size() != (vsize + 1)) {
        cout << "graph.size()!=(vsize+1)" << endl;
        quit();
    }

    vector<int>().swap(inedge);
    
    vector< pair<int, int> > edges;
    edges.reserve(edgenum);
    for (int i = 0; i < vsize; i++) {
        for (int j = graph[i].outstart, limit = graph[i+1].outstart; j < limit; j++)
            edges.push_back(make_pair(order[i], order[outedge[j]]));
    }
    if (edges.size() != edgenum) {
        cout << "edges.size()!=edgenum" << endl;
        quit();
    }

    for (int i = 0; i < vsize; i++) {
        graph[i].outdegree = graph[i].indegree = 0;
    }
    for (int i = 0; i < edges.size(); i++) {
        graph[edges[i].first].outdegree++;
        graph[edges[i].second].indegree++;
    }

    graph[0].outstart = 0;
    graph[0].instart = 0;
    for (int i = 1; i < vsize; i++) {
        graph[i].outstart = graph[i-1].outstart + graph[i-1].outdegree;
        graph[i].instart = graph[i-1].instart + graph[i-1].indegree;
    }
    graph[vsize].outstart = edgenum;
    graph[vsize].instart = edgenum;

    sort(edges.begin(), edges.end(), [](const pair<int, int>& a, const pair<int, int>& b) {
        if (a.first < b.first)
            return true;
        else if (a.first > b.first)
            return false;
        else {
            if (a.second <= b.second)
                return true;
            else
                return false;
        }
    });

    outedge.resize(edgenum);
    for (long long i = 0; i < edges.size(); i++) {
        outedge[i] = edges[i].second;
    }
    vector< pair<int, int> >().swap(edges);
    vector<int> inpos(vsize);
    for (int i = 0; i < vsize; i++) {
        inpos[i] = graph[i].instart;
    }
    inedge.resize(edgenum);
    for (int u = 0; u < vsize; u++) {
        for (int j = graph[u].outstart; j < graph[u].outstart + graph[u].outdegree; j++) {
            inedge[inpos[outedge[j]]] = u;
            inpos[outedge[j]]++;
        }
    }
}

// -------------------------- 图输出 --------------------------
void Graph::writeGraph(ostream& out) {
    for (int u = 0; u < vsize; u++) {
        for (int j = graph[u].outstart; j < graph[u].outdegree + graph[u].outstart; j++) {
            int v = outedge[j];
            out << u << '\t' << v << endl;
        }
    }
}

void Graph::PrintReOrderedGraph(const vector<int>& order) {
    ofstream out(("/dawn/mount/tmpdata/"+name + "_BFDSorder.txt").c_str());
    cout <<  "Output file: " +name + "_BFDSorder.txt" << endl;
    //vector<int>().swap(inedge);

    vector< vector<int> > ReOrderedGraph(vsize);
    int u, v;
    for (int i = 0; i < vsize; i++) {
        u = order[i];
        ReOrderedGraph[u].reserve(graph[i+1].outstart - graph[i].outstart);
        for (int j = graph[i].outstart; j < graph[i].outstart + graph[i].outdegree; j++) {
            v = order[outedge[j]];
            ReOrderedGraph[u].push_back(v);
        }
        //sort(ReOrderedGraph[u].begin(), ReOrderedGraph[u].end());
    }

    for (int u = 0; u < vsize; u++) {
        for (int j = 0; j < ReOrderedGraph[u].size(); j++) {
            out << u << '\t' << ReOrderedGraph[u][j] << '\n';
        }
    }
    out.close();
}

// -------------------------- 图分析 --------------------------
void Graph::GraphAnalysis() {
    vector<int> tmp(vsize);
    for (int i = 0; i < vsize; i++) {
        tmp[i] = graph[i].outdegree;
    }
    sort(tmp.begin(), tmp.end());
    
    cout << "outdegree:" << endl;
    vector<int>::iterator tmpit1, tmpit2;
    tmpit1 = tmp.begin();
    for (int i = 1; i < vsize; i *= 10) {
        tmpit2 = tmpit1;
        tmpit1 = upper_bound(tmp.begin(), tmp.end(), i);
        cout << i << ": " << tmpit1 - tmpit2 << endl;
    }

    for (int i = 0; i < vsize; i++) {
        tmp[i] = graph[i].indegree;
    }
    sort(tmp.begin(), tmp.end());
    
    cout << "indegree:" << endl;
    tmpit1 = tmp.begin();
    for (int i = 1; i < vsize; i *= 10) {
        tmpit2 = tmpit1;
        tmpit1 = upper_bound(tmp.begin(), tmp.end(), i);
        cout << i << ": " << tmpit1 - tmpit2 << endl;
    }
}

// -------------------------- 边去重 --------------------------
void Graph::RemoveDuplicate(const string& fullname) {
    FILE* fp;
    fp = fopen(fullname.c_str(), "r");
    if (fp == NULL) {
        cout << "Fail to open " << fullname << endl;
        quit();
    }

    char line[40];
    int u, v;
    const char* str = NULL;
    
    set< pair<int, int> > edges;

    while (feof(fp) != true) {
        if (fgets(line, 40, fp)) {
            u = v = 0;
            str = line;
            while (isdigit(*str))
                u = u * 10 + (*str++ - '0');
            str++;
            while (isdigit(*str))
                v = v * 10 + (*str++ - '0');

            if (u == v)
                continue;

            edges.insert(make_pair(u, v));
        }
    }
    
    fclose(fp);

    cout << "after remove, the size is " << edges.size() << endl;
    
    ofstream fout;
    fout.open("NoDuplicate.txt");
    for (set< pair<int, int> >::iterator it = edges.begin(); it != edges.end(); it++) {
        fout << it->first << '\t' << it->second << endl;
    }
    fout.close();
}

// -------------------------- 字符串处理 --------------------------
vector<string>& Graph::split(const string& s, char delim, vector<string>& elems) {
    int begin, end;

    begin = 0;
    end = s.find(delim);
    while (end != string::npos) {
        elems.push_back(s.substr(begin, end - begin));
        begin = end + 1;
        end = s.find(delim, begin);
    }
    if (begin != s.size()) {
        elems.push_back(s.substr(begin));
    }

    return elems;
}

vector<string> Graph::split(const string& s, char delim) {
    vector<string> elems;
    return split(s, delim, elems);
}

void Graph::strTrimRight(string& str) {
    string whitespaces(" \t\r\n");
    int index = str.find_last_not_of(whitespaces);
    if (index != string::npos) 
        str.erase(index + 1);
    else
        str.clear();
}

// -------------------------- 间隙成本分析 --------------------------
void Graph::GapCount() {
    int* gap = new int[vsize];
    memset(gap, 0, sizeof(int)*vsize);

    for (int i = 0; i < vsize; i++) {
        for (int j = graph[i].outstart + 1; j < graph[i].outdegree + graph[i].outstart; j++) {
            gap[outedge[j] - outedge[j-1]]++;
        }
        gap[outedge[graph[i].outstart]]++;
    }

    double entropy = 0;
    for (int i = 0; i < vsize; i++) {
        if (gap[i] == 0)
            continue;
        else {
            entropy += (double)gap[i]/edgenum * log2((double)gap[i]/edgenum);
        }
    }
    cout << "shannon: " << entropy << endl;
    delete[] gap;
}

double Graph::GapCost(vector<int>& order) {
    double gaplog = 0;
    double gaplog2 = 0;
    vector<int> edgelist;
    edgelist.reserve(100000);
    for (int i = 0; i < vsize; i++) {
        for (int j = graph[i].outstart + 1; j < graph[i].outdegree + graph[i].outstart; j++) {
            if (outedge[j] - outedge[j-1])
                gaplog += log(double(outedge[j] - outedge[j-1]))/log(double(2));
        }
        edgelist.clear();
        for (int j = graph[i].outstart; j < graph[i].outstart + graph[i].outdegree; j++) {
            edgelist.push_back(order[outedge[j]]);
        }
        sort(edgelist.begin(), edgelist.end());
        for (int j = 1; j < edgelist.size(); j++) {
            if (edgelist[j] - edgelist[j-1])
                gaplog2 += log(double(edgelist[j] - edgelist[j-1]))/log(double(2));
        }
    }
    cout << "original average gap cost: " << gaplog/edgenum << endl;
    cout << "new average gap cost: " << gaplog2/edgenum << endl;

    return gaplog2/edgenum;
}

// -------------------------- GorderGreedy 排序 --------------------------
void Graph::GorderGreedy(vector<int>& retorder, int window) {
    UnitHeap unitheap(vsize);
    vector<bool> popvexist(vsize, false);
    vector<int> order;
    int count = 0;
    vector<int> zero;
    zero.reserve(10000);
    order.reserve(vsize);
    const int hugevertex = sqrt((double)vsize);

    for (int i = 0; i < vsize; i++) {
        unitheap.LinkedList[i].key = graph[i].indegree;
        unitheap.update[i] = -graph[i].indegree;
    }
    unitheap.ReConstruct();

    int tmpindex, tmpweight;

    tmpweight = -1;
    for (int i = 0; i < vsize; i++) {
        if (graph[i].indegree > tmpweight) {
            tmpweight = graph[i].indegree;
            tmpindex = i;
        } else if (graph[i].indegree + graph[i].outdegree == 0) {
            unitheap.update[i] = INT_MAX/2;
            zero.push_back(i);
            unitheap.DeleteElement(i);
        }
    }

    order.push_back(tmpindex);
    unitheap.update[tmpindex] = INT_MAX/2;
    unitheap.DeleteElement(tmpindex);
    for (int i = graph[tmpindex].instart, limit1 = graph[tmpindex+1].instart; i < limit1; i++) {
        int u = inedge[i];
        if (graph[u].outdegree <= hugevertex) {
            if (unitheap.update[u] == 0) {
                unitheap.IncrementKey(u);
            } else {
#ifndef Release
                if (unitheap.update[u] == INT_MAX)
                    unitheap.update[u] = INT_MAX/2;
#endif
                unitheap.update[u]++;
            }
            
            if (graph[u].outdegree > 1)
                for (int j = graph[u].outstart, limit2 = graph[u+1].outstart; j < limit2; j++) {
                    int w = outedge[j];
                    if (unitheap.update[w] == 0) {
                        unitheap.IncrementKey(w);
                    } else {
#ifndef Release
                        if (unitheap.update[w] == INT_MAX)
                            unitheap.update[w] = INT_MAX/2;
#endif
                        unitheap.update[w]++;
                    }
                }
        }
    }
    if (graph[tmpindex].outdegree <= hugevertex) {
        for (int i = graph[tmpindex].outstart, limit1 = graph[tmpindex+1].outstart; i < limit1; i++) {
            int w = outedge[i];
            if (unitheap.update[w] == 0) {
                unitheap.IncrementKey(w);
            } else {
#ifndef Release
                if (unitheap.update[w] == INT_MAX)
                    unitheap.update[w] = INT_MAX/2;
#endif
                unitheap.update[w]++;
            }
        }
    }

#ifndef Release
    clock_t time1, time2, time3, time4;
    clock_t sum1 = 0, sum2 = 0, sum3 = 0;
#endif

    while (count < vsize - 1 - zero.size()) {
#ifndef Release
        if (count%1000000 == 0) {
            cout << count << endl;
            cout << "sum1: " << sum1 << endl;
            cout << "sum2: " << sum2 << endl;
            cout << "sum3: " << sum3 << endl;
            cout << endl;
            sum1 = sum2 = sum3 = 0;
        }
                
        time1 = clock();
#endif

        int v = unitheap.ExtractMax();
        count++;
#ifndef Release
        time2 = clock();
#endif
        order.push_back(v);
        unitheap.update[v] = INT_MAX/2;

        int popv;
        if (count - window >= 0)
            popv = order[count - window];
        else
            popv = -1;

        if (popv >= 0) {
            if (graph[popv].outdegree <= hugevertex) {
                for (int i = graph[popv].outstart, limit1 = graph[popv+1].outstart; i < limit1; i++) {
                    int w = outedge[i];
                    unitheap.update[w]--;
#ifndef Release
                    if (unitheap.update[w] == 0)
                        unitheap.update[w] = INT_MAX/2;
#endif
                }
            }

            for (int i = graph[popv].instart, limit1 = graph[popv+1].instart; i < limit1; i++) {
                int u = inedge[i];
                if (graph[u].outdegree <= hugevertex) {
                    unitheap.update[u]--;
#ifndef Release
                    if (unitheap.update[u] == 0)
                        unitheap.update[u] = INT_MAX/2;
#endif
                    if (graph[u].outdegree > 1)
                        if (binary_search(outedge.data() + graph[u].outstart, outedge.data() + graph[u+1].outstart, v) == false) {
                            for (int j = graph[u].outstart, limit2 = graph[u+1].outstart; j < limit2; j++) {
                                int w = outedge[j];
                                unitheap.update[w]--;
#ifndef Release
                                if (unitheap.update[w] == 0)
                                    unitheap.update[w] = INT_MAX/2;
#endif
                            }
                        } else {
                            popvexist[u] = true;
                        }
                }
            }
        }

#ifndef Release
        time3 = clock();
#endif
        if (graph[v].outdegree <= hugevertex) {
            for (int i = graph[v].outstart, limit1 = graph[v+1].outstart; i < limit1; i++) {
                int w = outedge[i];
                if (unlikely(unitheap.update[w] == 0)) {
                    unitheap.IncrementKey(w);
                } else {
#ifndef Release
                    if (unitheap.update[w] == INT_MAX)
                        unitheap.update[w] = INT_MAX/2;
#endif
                    unitheap.update[w]++;
                }
            }
        }

        for (int i = graph[v].instart, limit1 = graph[v+1].instart; i < limit1; i++) {
            int u = inedge[i];
            if (graph[u].outdegree <= hugevertex) {
                if (unlikely(unitheap.update[u] == 0)) {
                    unitheap.IncrementKey(u);
                } else {
#ifndef Release
                    if (unitheap.update[u] == INT_MAX)
                        unitheap.update[u] = INT_MAX/2;
#endif
                    unitheap.update[u]++;
                }
                
                if (popvexist[u] == false) {
                    if (graph[u].outdegree > 1)
                        for (int j = graph[u].outstart, limit2 = graph[u+1].outstart; j < limit2; j++) {
                            int w = outedge[j];
                            if (unlikely(unitheap.update[w] == 0)) {
                                unitheap.IncrementKey(w);
                            } else {
#ifndef Release
                                if (unitheap.update[w] == INT_MAX)
                                    unitheap.update[w] = INT_MAX/2;
#endif
                                unitheap.update[w]++;
                            }
                        }
                } else {
                    popvexist[u] = false;
                }
            }
        }

#ifndef Release
        time4 = clock();
        sum1 += time2 - time1;
        sum2 += time3 - time2;
        sum3 += time4 - time3;
#endif
    }
    order.insert(order.end() - 1, zero.begin(), zero.end());

#ifndef Release
    vector<int> tmporder = order;
    sort(tmporder.begin(), tmporder.end());
    for (int i = 0; i < tmporder.size() - 1; i++) {
        if (tmporder[i] == tmporder[i+1]) {
            cout << "same elements: " << tmporder[i] << endl;
            system("pause");
        }
    }
    for (int i = 0; i < tmporder.size(); i++) {
        if (tmporder[i] != i) {
            cout << tmporder[i] << '\t' << i << endl;
            system("pause");
        }
    }
    tmporder = vector<int>();
#endif

    retorder.clear();
    retorder.resize(vsize);
    for (int i = 0; i < vsize; i++) {
        retorder[order[i]] = i;
    }
}

// -------------------------- RCM 排序 --------------------------
void Graph::RCMOrder(vector<int>& retorder) {
    queue<int> que;
    bool* BFSflag = new bool[vsize];
    bool* QueFlag = new bool[vsize];
    memset(BFSflag, 0, sizeof(bool)*vsize);
    memset(QueFlag, 0, sizeof(bool)*vsize);

    vector<int> tmp;
    vector<int> degreevertex(vsize);
    for (int i = 0; i < vsize; i++) {
        degreevertex[i] = i;
    }

    sort(degreevertex.begin(), degreevertex.end(), [&](const int& a, const int& b) -> bool {
        if (graph[a].outdegree + graph[a].indegree < graph[b].outdegree + graph[b].indegree)
            return true;
        else
            return false;
    });

    int now;
    vector<int> order;

    for (int k = 0; k < vsize; k++) {
        int i = degreevertex[k];
        if (BFSflag[i] == false) {
            que.push(i);
            BFSflag[i] = true;
            order.push_back(i);

            while (que.empty() == false) {
                now = que.front();
                que.pop();

                tmp.clear();
                for (int it = graph[now].outstart, limit = graph[now+1].outstart; it < limit; it++) {
                    tmp.push_back(outedge[it]);
                }
                sort(tmp.begin(), tmp.end(), [&](const int& a, const int& b) -> bool {
                    if (graph[a].outdegree + graph[a].indegree < graph[b].outdegree + graph[b].indegree)
                        return true;
                    else
                        return false;
                });
                if (tmp.size() != graph[now].outdegree)
                    cout << "tmp.size()!=graph[now].outdegree" << endl;

                for (int i = 0; i < tmp.size(); i++) {
                    if (BFSflag[tmp[i]] == false) {
                        que.push(tmp[i]);
                        BFSflag[tmp[i]] = true;
                        order.push_back(tmp[i]);
                    }
                }
            }
        }
    }

    delete[] BFSflag;
    delete[] QueFlag;

    if (order.size() != vsize) {
        cout << "order.size()!=vsize" << endl;
        quit();
    }

    retorder.resize(vsize);
    for (int i = 0; i < order.size(); i++) {
        retorder[order[i]] = order.size() - 1 - i;
    }
}

// -------------------------- BFDS 排序（论文核心算法） --------------------------
void Graph::BFDSOrder(vector<int>& retorder) {
    retorder.clear();
    retorder.resize(vsize, -1); // 初始化：原顶点ID -> 新ID映射，-1表示未分配
    vector<bool> visited(vsize, false); // 标记顶点是否已访问
    vector<int> deferred_low_degree; // 度数为1或2的顶点，延后分配ID
    deferred_low_degree.reserve(vsize);
    int new_id = 0;

    // 步骤1：找到入度最大的顶点作为起始顶点
    int start_vertex = -1;
    int max_indegree = -1;
    for (int i = 0; i < vsize; ++i) {
        if (graph[i].indegree > max_indegree) {
            max_indegree = graph[i].indegree;
            start_vertex = i;
        }
    }
    if (start_vertex == -1) {
        cout << "Graph has no vertices!" << endl;
        quit();
    }

    // 初始化活跃顶点集合（用vector存储，方便排序）
    vector<int> current_active;
    current_active.reserve(vsize); // 预分配空间，提升效率
    current_active.push_back(start_vertex);
    visited[start_vertex] = true;
    retorder[start_vertex] = new_id++;


    for (int i = 0; i < vsize; ++i) {
        if (graph[i].outdegree <= 1 && i != start_vertex) {
            visited[i] = true;
            deferred_low_degree.push_back(i);
            
        }
    }
    for (int i = 0; i < vsize; ++i){ 
        // 步骤2：迭代处理活跃顶点，实现广度优先+入度排序
        while (!current_active.empty()) {
            // 子步骤2.1：对当前活跃顶点按入度降序排序（核心：入度第二优先级）
            int max_degree_in_active = -1;
            int min_degree_in_active = INT_MAX;
            for(int u : current_active) {
                max_degree_in_active = max(max_degree_in_active, graph[u].indegree+graph[u].outdegree);
                min_degree_in_active = min(min_degree_in_active, graph[u].indegree+graph[u].outdegree);
            }
            vector<int> degree_buckets(5); // 4个桶：0-25%、25-50%、50-75%、75-100%
            degree_buckets[0]= INT_MAX;
            degree_buckets[1]= int (min_degree_in_active + (max_degree_in_active - min_degree_in_active)  / 4);
            degree_buckets[2]= int (min_degree_in_active + (max_degree_in_active - min_degree_in_active)  / 2);
            degree_buckets[3]= int (min_degree_in_active + (max_degree_in_active - min_degree_in_active)  * 3 / 4);
            degree_buckets[4]= 0;


            // sort(current_active.begin(), current_active.end(),
            //      [&](int a, int b) {
            //          // 入度大的顶点优先；入度相同则按原ID排序（保证稳定性）
            //          if (graph[a].indegree != graph[b].indegree) {
            //              return graph[a].indegree > graph[b].indegree;
            //          } else {
            //              return a < b;
            //          }
            //      });

            vector<int> next_active; // 下一轮活跃顶点集合
            next_active.reserve(vsize);

            // 子步骤2.2：遍历每个活跃顶点的出边，分配新ID
            for(int t=0; t<4; t++)
            {
                int r=degree_buckets[t];
                int l=degree_buckets[t+1];
                for (int u : current_active) {
                    // 遍历u的所有出邻居（从outedge中获取）
                    int degree_u = graph[u].outdegree;
                    if(degree_u >= l && degree_u < r){
                        int out_start = graph[u].outstart;
                        int out_end = graph[u+1].outstart; // 利用outstart的连续性，避免计算outdegree
                        for (int j = out_start; j < out_end; ++j) {
                            int v = outedge[j]; // v是u的出邻居（原顶点ID）
                            if (!visited[v]) {
                                visited[v] = true;
                                const int outdeg = graph[v].outdegree; // 仅看出度
                                if (outdeg <= 1) { // 出度1延后分配
                                    deferred_low_degree.push_back(v);
                                    //cout<<"defer low degree vertex: "<<v<<endl;
                                } else {
                                    retorder[v] = new_id++; // 分配连续新ID
                                    next_active.push_back(v);
                                    int out_start2 = graph[v].outstart;
                                    int out_end2 = graph[v+1].outstart; 
                                    //第二轮
                                    for(int k = out_start2; k < out_end2; ++k) {
                                        int w = outedge[k];
                                        if (!visited[w] && graph[w].outdegree < degree_u) { // 仅将出度大于1的邻居加入下一轮活跃集合//这里可能出问题
                                            visited[w] = true;
                                            int outdeg2 = graph[w].outdegree; // 仅看出度
                                            if (outdeg2 <= 1) { // 出度1延后分配
                                                deferred_low_degree.push_back(w);
                                                //cout<<"defer low degree vertex: "<<w<<endl;
                                            } else {
                                                retorder[w] = new_id++; // 分配连续新ID
                                                next_active.push_back(w);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            // 切换到下一轮活跃顶点
            current_active.swap(next_active); // 高效交换vector，避免拷贝
        }
        if(visited[i] == false){
            visited[i] = true;
            retorder[i] = new_id++;
            current_active.push_back(i);
        }else{
            continue;
        }
    }

    // 步骤3：处理孤立顶点（未被BFS遍历到的顶点）
    for (int i = 0; i < vsize; ++i) {
        if (!visited[i]) {
            retorder[i] = new_id++;
        }
    }

    // 处理遍历过程中延后的低度数顶点
    for (int v : deferred_low_degree) {
        retorder[v] = new_id++;
    }
    
    // 验证：确保所有顶点都分配了新ID
#ifndef Release
    for (int i = 0; i < vsize; ++i) {
        if (retorder[i] == -1) {
            cout << "Error: Vertex " << i << " has no new ID in BFDS!" << endl;
            quit();
        }
    }
#endif
}

// -------------------------- 出度分箱（论文核心算法） --------------------------
void Graph::OutDegreeBinning(const vector<int>& bfds_order, size_t min_bin_size, vector<int>& retorder) {
    retorder.clear();
    retorder.resize(vsize, -1);

    // 步骤1：计算每个顶点的出边数据大小（假设每个邻居ID占4字节，简化计算）
    const size_t edge_entry_size = 4; // 可根据实际存储调整（如8字节for 64位ID）
    vector<size_t> vertex_edge_size(vsize, 0);
    size_t total_edge_size = 0;
    for (int old_id = 0; old_id < vsize; ++old_id) {
        vertex_edge_size[old_id] = graph[old_id].outdegree * edge_entry_size;
        total_edge_size += vertex_edge_size[old_id];
    }

    // 步骤2：生成BFDS排序后的顶点列表（按BFDS新ID升序排列原ID）
    vector<int> bfds_sorted_vertices(vsize);
    for (int old_id = 0; old_id < vsize; ++old_id) {
        int bfds_new_id = bfds_order[old_id];
        bfds_sorted_vertices[bfds_new_id] = old_id;
    }

    // 步骤3：按出度升序排序BFDS后的顶点（便于分箱小出度顶点）
    sort(bfds_sorted_vertices.begin(), bfds_sorted_vertices.end(),
         [&](int a, int b) {
             return graph[a].outdegree < graph[b].outdegree;
         });

    // 步骤4：按指数衰减策略分箱（50%、25%、12.5%...）
    vector<vector<int>> bins;
    size_t remaining_size = total_edge_size;
    size_t current_bin_target_size = total_edge_size * 0.5; // 第一个bin占50%
    vector<int> current_bin;
    size_t current_bin_size = 0;

    for (int old_id : bfds_sorted_vertices) {
        size_t ve_size = vertex_edge_size[old_id];
        // 若当前bin加入顶点后超目标，或当前bin为空且顶点大小超最小bin，则新建bin
        if (!current_bin.empty() && (current_bin_size + ve_size > current_bin_target_size) ||
            (current_bin.empty() && ve_size > min_bin_size)) {
            bins.push_back(current_bin);
            current_bin.clear();
            current_bin_size = 0;
            // 下一个bin目标大小减半，且不小于最小bin大小
            current_bin_target_size = max(min_bin_size, current_bin_target_size / 2);
        }
        current_bin.push_back(old_id);
        current_bin_size += ve_size;
    }
    // 添加最后一个bin
    if (!current_bin.empty()) {
        bins.push_back(current_bin);
    }

    // 步骤5：反转bin顺序（使平均出度从高到低存储），分配最终新ID
    reverse(bins.begin(), bins.end());
    int final_new_id = 0;
    for (const auto& bin : bins) {
        for (int old_id : bin) {
            retorder[old_id] = final_new_id++;
        }
    }

    // 验证：确保所有顶点都分配了最终ID
#ifndef Release
    for (int i = 0; i < vsize; ++i) {
        if (retorder[i] == -1) {
            cout << "Error: Vertex " << i << " has no new ID in Binning!" << endl;
            quit();
        }
    }
#endif
}

// -------------------------- IOE-Order 完整流程 --------------------------
void Graph::IOEOrder(size_t min_bin_size, vector<int>& retorder) {
    vector<int> bfds_order;
    BFDSOrder(bfds_order); // 第一步：BFDS排序
    //OutDegreeBinning(bfds_order, min_bin_size, retorder); // 第二步：出度分箱
}

// -------------------------- 局部性分数计算 --------------------------
unsigned long long Graph::LocalityScore(const int w) {
    unsigned long long sum = 0;
    for (int i = 0; i < vsize; i++) {
        for (int j = i - 1; j >= i - w && j >= 0; j--) {
            sum += IntersectionSize(inedge.data() + graph[i].instart, inedge.data() + graph[j].instart, graph[i].indegree, graph[j].indegree, -1);
            if (binary_search(inedge.data() + graph[i].instart, inedge.data() + graph[i].instart + graph[i].indegree, j))
                sum++;
            if (binary_search(inedge.data() + graph[j].instart, inedge.data() + graph[j].instart + graph[j].indegree, i))
                sum++;
        }
    }
    return sum;
}