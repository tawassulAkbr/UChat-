#ifndef GRAPH_H
#define GRAPH_H

#include "structures.h"
#include <iostream>
using namespace std;

struct Edge
{
    int to;
    int weight;
    Edge() : to(-1), weight(0) {}
    Edge(int t, int w) : to(t), weight(w) {}
};

class Graph
{
private:
    // adjacency list
    DynamicArray<Edge>* adj; // adj[userIndex] = edges
    int* idToIndex;          // map userID -> array index
    int* indexToID;          // map array index -> userID
    int nodeCount;
    int maxNodes;

    int indexOf(int userID) const
    {
        for (int i = 0; i < nodeCount; i++)
            if (indexToID[i] == userID)
                return i;
        return -1;
    }

public:
    Graph(int maxN = MAX_USERS)
        : nodeCount(0), maxNodes(maxN)
    {
        adj = new DynamicArray<Edge>[maxN];
        idToIndex = new int[maxN];
        indexToID = new int[maxN];
        for (int i = 0; i < maxN; i++)
            idToIndex[i] = -1;
    }

    ~Graph()
    {
        delete[] adj;
        delete[] idToIndex;
        delete[] indexToID;
    }

    // Add a user
    bool addNode(int userID)
    {
        if (nodeCount >= maxNodes)
            return false;
        if (indexOf(userID) != -1)
            return false; // user already exists
        int idx = nodeCount++;
        indexToID[idx] = userID;
        return true;
    }

    // Remove a user and all its edges
    void removeNode(int userID)
    {
        int idx = indexOf(userID);
        if (idx == -1)
            return;

        for (int i = 0; i < nodeCount; i++)
        {
            if (i == idx)
                continue;
            for (int j = 0; j < adj[i].size(); j++)
            {
                if (adj[i][j].to == userID)
                {
                    adj[i].remove(j);
                    break;
                }
            }
        }

        // Overwrite this slot with the last node
        adj[idx] = adj[nodeCount - 1];
        adj[nodeCount - 1].clear();
        indexToID[idx] = indexToID[nodeCount - 1];
        nodeCount--;
    }

    // Add or update a friendship edge
    void addEdge(int u, int v, int weight)
    {
        int iu = indexOf(u), iv = indexOf(v);
        if (iu == -1 || iv == -1)
            return;

        // Update if already exists
        for (int i = 0; i < adj[iu].size(); i++)
        {
            if (adj[iu][i].to == v)
            {
                adj[iu][i].weight = weight;
                goto other;
            }
        }
        adj[iu].push_back(Edge(v, weight));

    other:
        for (int i = 0; i < adj[iv].size(); i++)
        {
            if (adj[iv][i].to == u)
            {
                adj[iv][i].weight = weight;
                return;
            }
        }
        adj[iv].push_back(Edge(u, weight));
    }

    void increaseWeight(int u, int v, int delta)
    {
        int iu = indexOf(u), iv = indexOf(v);
        if (iu == -1 || iv == -1)
            return;
        for (int i = 0; i < adj[iu].size(); i++)
            if (adj[iu][i].to == v)
            {
                adj[iu][i].weight += delta;
                break;
            }
        for (int i = 0; i < adj[iv].size(); i++)
            if (adj[iv][i].to == u)
            {
                adj[iv][i].weight += delta;
                break;
            }
    }

    void removeEdge(int u, int v)
    {
        int iu = indexOf(u), iv = indexOf(v);
        if (iu == -1 || iv == -1)
            return;
        for (int i = 0; i < adj[iu].size(); i++)
            if (adj[iu][i].to == v)
            {
                adj[iu].remove(i);
                break;
            }
        for (int i = 0; i < adj[iv].size(); i++)
            if (adj[iv][i].to == u)
            {
                adj[iv].remove(i);
                break;
            }
    }

    bool areFriends(int u, int v) const
    {
        int iu = indexOf(u);
        if (iu == -1)
            return false;
        for (int i = 0; i < adj[iu].size(); i++)
            if (adj[iu][i].to == v)
                return true;
        return false;
    }

    int getWeight(int u, int v) const
    {
        int iu = indexOf(u);
        if (iu == -1)
            return 0;
        for (int i = 0; i < adj[iu].size(); i++)
            if (adj[iu][i].to == v)
                return adj[iu][i].weight;
        return 0;
    }

    DynamicArray<int> getNeighbors(int userID) const
    {
        DynamicArray<int> neighbors;
        int iu = indexOf(userID);
        if (iu == -1)
            return neighbors;
        for (int i = 0; i < adj[iu].size(); i++)
            neighbors.push_back(adj[iu][i].to);
        return neighbors;
    }

    DynamicArray<Edge> getEdges(int userID) const
    {
        DynamicArray<Edge> edges;
        int iu = indexOf(userID);
        if (iu == -1)
            return edges;
        return adj[iu];
    }

    int getNodeCount() const { return nodeCount; }
    int getIDAt(int idx) const { return indexToID[idx]; }

    // use shortest path
    DynamicArray<int> strongestPath(int src, int dst) const
    {
        const int INF = -1000000;
        int* dist = new int[maxNodes];
        int* prev = new int[maxNodes];
        bool* visited = new bool[maxNodes];

        for (int i = 0; i < maxNodes; i++)
        {
            dist[i] = INF;
            prev[i] = -1;
            visited[i] = false;
        }

        int isrc = indexOf(src);
        int idst = indexOf(dst);
        DynamicArray<int> path;

        if (isrc == -1 || idst == -1)
        {
            delete[] dist;
            delete[] prev;
            delete[] visited;
            return path;
        }

        dist[isrc] = 0;
        // using min heap with negatice to simulate max heap
        MinHeap<int> pq(nodeCount + 1);
        pq.insert(isrc, 0);

        while (!pq.empty())
        {
            int u = pq.extractMin();
            if (visited[u])
                continue;
            visited[u] = true;
            if (u == idst)
                break;

            for (int i = 0; i < adj[u].size(); i++)
            {
                int vID = adj[u][i].to;
                int iv = indexOf(vID);
                if (iv == -1 || visited[iv])
                    continue;
                int nd = dist[u] + adj[u][i].weight;
                if (nd > dist[iv])
                {
                    dist[iv] = nd;
                    prev[iv] = u;
                    pq.insert(iv, -nd); // negate for max
                }
            }
        }

        // Reconstruct path
        if (dist[idst] == INF)
        {
            delete[] dist;
            delete[] prev;
            delete[] visited;
            return path;
        }

        Stack<int> stk(nodeCount + 1);
        int cur = idst;
        while (cur != -1)
        {
            stk.push(cur);
            cur = prev[cur];
        }
        while (!stk.empty())
            path.push_back(indexToID[stk.pop()]);

        delete[] dist;
        delete[] prev;
        delete[] visited;
        return path;
    }

    // bfs
    DynamicArray<int> bfs(int src) const
    {
        DynamicArray<int> visited_ids;
        bool* visited = new bool[maxNodes];
        for (int i = 0; i < maxNodes; i++)
            visited[i] = false;

        int isrc = indexOf(src);
        if (isrc == -1)
        {
            delete[] visited;
            return visited_ids;
        }

        Queue<int> q(nodeCount + 1);
        q.enqueue(isrc);
        visited[isrc] = true;

        while (!q.empty())
        {
            int u = q.dequeue();
            visited_ids.push_back(indexToID[u]);
            for (int i = 0; i < adj[u].size(); i++)
            {
                int vID = adj[u][i].to;
                int iv = indexOf(vID);
                if (iv != -1 && !visited[iv])
                {
                    visited[iv] = true;
                    q.enqueue(iv);
                }
            }
        }
        delete[] visited;
        return visited_ids;
    }

    // dfs based community detection
    DynamicArray<DynamicArray<int>> detectCommunities() const
    {
        DynamicArray<DynamicArray<int>> communities;
        bool* visited = new bool[maxNodes];
        for (int i = 0; i < maxNodes; i++)
            visited[i] = false;

        for (int i = 0; i < nodeCount; i++)
        {
            if (!visited[i])
            {
                DynamicArray<int> component;
                Stack<int> stk(nodeCount + 1);
                stk.push(i);
                visited[i] = true;
                while (!stk.empty())
                {
                    int u = stk.pop();
                    component.push_back(indexToID[u]);
                    for (int j = 0; j < adj[u].size(); j++)
                    {
                        int vID = adj[u][j].to;
                        int iv = indexOf(vID);
                        if (iv != -1 && !visited[iv])
                        {
                            visited[iv] = true;
                            stk.push(iv);
                        }
                    }
                }
                communities.push_back(component);
            }
        }
        delete[] visited;
        return communities;
    }

    void displayGraph() const
    {
        cout << "\n=== Social Network Graph ===\n";
        for (int i = 0; i < nodeCount; i++)
        {
            cout << "User " << indexToID[i] << " -> ";
            for (int j = 0; j < adj[i].size(); j++)
            {
                cout << "[User " << adj[i][j].to
                    << ", w=" << adj[i][j].weight << "] ";
            }
            cout << "\n";
        }
    }
};

#endif