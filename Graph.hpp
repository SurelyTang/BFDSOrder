#ifndef GRAPH_H
#define GRAPH_H

#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <algorithm>
#include <set>
#include <utility>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <climits>
#include <cmath>
#include <fstream>
#include <unordered_map>

using namespace std;

#ifdef __GNUC__
#define likely(cond) __builtin_expect(!!(cond), 1)
#define unlikely(cond) __builtin_expect(!!(cond), 0)
#else
#define likely(cond) (!!(cond))
#define unlikely(cond) (!!(cond))
#endif // GNUC

namespace Gorder {

// 顶点信息结构体：存储出度、入度、出边起始偏移、入边起始偏移
struct VertexInfo {
    int outdegree;   // 出度
    int indegree;    // 入度
    long long outstart; // 出边在 outedge 数组中的起始索引
    long long instart;  // 入边在 inedge 数组中的起始索引
    VertexInfo() : outdegree(0), indegree(0), outstart(0), instart(0) {}
};

// 小根堆/大根堆辅助结构体（用于 GorderGreedy 算法）
struct UnitHeap {
    struct Node {
        int key;
        int vertex;
        Node() : key(0), vertex(-1) {}
        Node(int k, int v) : key(k), vertex(v) {}
    };

    vector<Node> LinkedList;
    vector<int> pos;
    vector<int> update;
    int size;

    UnitHeap(int vsize) {
        size = vsize;
        LinkedList.resize(vsize);
        pos.resize(vsize);
        update.resize(vsize, 0);
        for (int i = 0; i < vsize; ++i) {
            LinkedList[i].vertex = i;
            pos[i] = i;
        }
    }

    void ReConstruct() {
        for (int i = size / 2 - 1; i >= 0; --i) {
            Heapify(i);
        }
    }

    void Heapify(int i) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int largest = i;
        if (left < size && LinkedList[left].key > LinkedList[largest].key) {
            largest = left;
        }
        if (right < size && LinkedList[right].key > LinkedList[largest].key) {
            largest = right;
        }
        if (largest != i) {
            swap(LinkedList[i], LinkedList[largest]);
            pos[LinkedList[i].vertex] = i;
            pos[LinkedList[largest].vertex] = largest;
            Heapify(largest);
        }
    }

    int ExtractMax() {
        if (size == 0) return -1;
        Node maxNode = LinkedList[0];
        LinkedList[0] = LinkedList[size - 1];
        pos[LinkedList[0].vertex] = 0;
        size--;
        Heapify(0);
        return maxNode.vertex;
    }

    void IncrementKey(int v) {
        int i = pos[v];
        LinkedList[i].key++;
        while (i > 0 && LinkedList[(i - 1) / 2].key < LinkedList[i].key) {
            swap(LinkedList[i], LinkedList[(i - 1) / 2]);
            pos[LinkedList[i].vertex] = i;
            pos[LinkedList[(i - 1) / 2].vertex] = (i - 1) / 2;
            i = (i - 1) / 2;
        }
    }

    void DeleteElement(int v) {
        int i = pos[v];
        LinkedList[i].key = INT_MAX;
        while (i > 0 && LinkedList[(i - 1) / 2].key < LinkedList[i].key) {
            swap(LinkedList[i], LinkedList[(i - 1) / 2]);
            pos[LinkedList[i].vertex] = i;
            pos[LinkedList[(i - 1) / 2].vertex] = (i - 1) / 2;
            i = (i - 1) / 2;
        }
        ExtractMax();
    }
};

// 图类：包含图的存储、读取、排序、输出等核心功能
class Graph {
private:
    string name;                // 图名称（用于输出文件前缀）
    int vsize;                  // 顶点数量（最大顶点ID+1）
    long long edgenum;          // 边数量
    vector<VertexInfo> graph;   // 每个顶点的信息（出度、入度、偏移量）
    vector<int> outedge;        // 出边列表：存储所有边的目标顶点ID（按顶点顺序排列）
    vector<int> inedge;         // 入边列表：存储所有边的源顶点ID（按顶点顺序排列）

    // 辅助函数：计算两个有序数组的交集大小（用于局部性分数计算）
    int IntersectionSize(const int* a, const int* b, int lenA, int lenB, int threshold) {
        int count = 0;
        int i = 0, j = 0;
        while (i < lenA && j < lenB) {
            if (a[i] == b[j]) {
                count++;
                if (threshold != -1 && count >= threshold) break;
                i++;
                j++;
            } else if (a[i] < b[j]) {
                i++;
            } else {
                j++;
            }
        }
        return count;
    }

    // 辅助函数：程序退出（错误处理）
    void quit() {
        exit(1);
    }

public:
    // 构造函数/析构函数
    Graph();
    ~Graph();

    // 基础操作：清空图数据
    void clear();

    // 文件操作：获取/设置文件名
    string getFilename();
    void setFilename(string name);

    // 图读取：读取 txt 格式的有向图（支持注释行跳过）
    void readGraph(const string& fullname);

    // 图转换：根据排序结果重新组织图结构
    void Transform();

    // 图输出：将重排序后的图写入输出流
    void writeGraph(ostream& out);

    // 输出重排序后的图文件（格式：新ID\t新ID）
    void PrintReOrderedGraph(const vector<int>& order);

    // 图分析：输出出度/入度分布统计
    void GraphAnalysis();

    // 去重：移除图中的重复边，输出到 NoDuplicate.txt
    void RemoveDuplicate(const string& fullname);

    // 字符串分割：按分隔符分割字符串
    vector<string>& split(const string& s, char delim, vector<string>& elems);
    vector<string> split(const string& s, char delim);

    // 字符串处理：去除字符串右侧空白字符
    void strTrimRight(string& str);

    // 间隙成本分析：计算边列表的间隙熵（反映局部性）
    void GapCount();

    // 间隙成本计算：对比排序前后的平均间隙成本
    double GapCost(vector<int>& order);

    // GorderGreedy 排序：贪心窗口优化局部性
    void GorderGreedy(vector<int>& retorder, int window);

    // RCM 排序：反向 Cuthill-McKee 排序（降低矩阵带宽）
    void RCMOrder(vector<int>& retorder);

    // BFDS 排序：广度优先+入度第二排序（IOE-Order 第一步）
    void BFDSOrder(vector<int>& retorder);

    // 出度分箱：基于 BFDS 排序结果进行分箱（IOE-Order 第二步）
    // 参数：bfds_order - BFDS 排序结果；min_bin_size - 最小 bin 大小（字节）；retorder - 最终排序结果
    void OutDegreeBinning(const vector<int>& bfds_order, size_t min_bin_size, vector<int>& retorder);

    // IOE-Order 完整流程：BFDS 排序 + 出度分箱
    void IOEOrder(size_t min_bin_size, vector<int>& retorder);

    // 局部性分数计算：评估排序后的顶点局部性（窗口大小 w）
    unsigned long long LocalityScore(const int w);
};

} // namespace Gorder

#endif // GRAPH_H