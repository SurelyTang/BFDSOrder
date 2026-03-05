#include "Graph.hpp"
#include <iostream>
#include <string>
using namespace Gorder;
using namespace std;

int main() {
    // 1. 初始化图对象
    Graph g;

    // 2. 读取 soc-LiveJournal1.txt 图文件（替换为你的文件路径）
    string graph_path = "/home/tangxl/data/soc-LiveJournal1.txt";
    //string graph_path = "/home/tangxl/data/twitter_tv.net";
    cout << "Reading graph file: " << graph_path << endl;
    g.readGraph(graph_path);
    g.setFilename("soc-LiveJournal1"); // 输出文件名前缀
    //g.setFilename("twitter_tv"); // 输出文件名前缀

    // 3. 执行 BFDS 排序（核心步骤）
    vector<int> bfds_order;
    cout << "Starting BFDS ordering..." << endl;
    g.BFDSOrder(bfds_order);
    cout << "BFDS ordering completed!" << endl;

    // 4. 输出重排序后的图（格式：新ID\t新ID，适配半外部图系统）
    cout << "Writing reordered graph..." << endl;
    g.PrintReOrderedGraph(bfds_order);
    cout << "Reordered graph written to: soc-LiveJournal1_bfds_BFDSorder.txt" << endl;

    // // 5. （可选）分析排序效果（间隙成本、局部性分数）
    // cout << "Analyzing ordering effect..." << endl;
    // g.GapCost(bfds_order); // 输出平均间隙成本（越小越好，说明局部性越强）
    // unsigned long long locality = g.LocalityScore(100);
    // cout << "Locality Score (window=100): " << locality << endl;

    return 0;
}