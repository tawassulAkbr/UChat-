#ifndef STRUCTURES_H
#define STRUCTURES_H

#include <iostream>
#include <string>


const int MAX_USERS = 1000;

// dynamic arrays
template <typename T>
class DynamicArray
{
private:
    T* data;
    int capacity;
    int size_;

    void resize()
    {
        capacity *= 2;
        T* newData = new T[capacity];
        for (int i = 0; i < size_; i++)
            newData[i] = data[i];
        delete[] data;
        data = newData;
    }

public:
    DynamicArray() : capacity(8), size_(0) { data = new T[capacity]; }
    DynamicArray(int cap) : capacity(cap), size_(0) { data = new T[capacity]; }

    DynamicArray(const DynamicArray& other) : capacity(other.capacity), size_(other.size_)
    {
        data = new T[capacity];
        for (int i = 0; i < size_; i++)
            data[i] = other.data[i];
    }

    DynamicArray& operator=(const DynamicArray& other)
    {
        if (this == &other)
            return *this;
        delete[] data;
        capacity = other.capacity;
        size_ = other.size_;
        data = new T[capacity];
        for (int i = 0; i < size_; i++)
            data[i] = other.data[i];
        return *this;
    }

    ~DynamicArray() { delete[] data; }

    void push_back(const T& val)
    {
        if (size_ == capacity)
            resize();
        data[size_++] = val;
    }

    void remove(int idx)
    {
        for (int i = idx; i < size_ - 1; i++)
            data[i] = data[i + 1];
        size_--;
    }

    bool removeValue(const T& val)
    {
        for (int i = 0; i < size_; i++)
        {
            if (data[i] == val)
            {
                remove(i);
                return true;
            }
        }
        return false;
    }

    bool contains(const T& val) const
    {
        for (int i = 0; i < size_; i++)
            if (data[i] == val)
                return true;
        return false;
    }

    T& operator[](int i) { return data[i]; }
    const T& operator[](int i) const { return data[i]; }
    int size() const { return size_; }
    bool empty() const { return size_ == 0; }
    void clear() { size_ = 0; }
};

// bfs
template <typename T>
class Queue
{
    T* data;
    int front_, back_, size_, capacity;

public:
    Queue(int cap = 512) : front_(0), back_(0), size_(0), capacity(cap) { data = new T[cap]; }
    ~Queue() { delete[] data; }
    void enqueue(const T& val)
    {
        data[back_] = val;
        back_ = (back_ + 1) % capacity;
        size_++;
    }
    T dequeue()
    {
        T v = data[front_];
        front_ = (front_ + 1) % capacity;
        size_--;
        return v;
    }
    bool empty() const { return size_ == 0; }
};

// stack for undo operations
template <typename T>
class Stack
{
    T* data;
    int top_;
    int capacity;

public:
    Stack(int cap = 256) : top_(-1), capacity(cap) { data = new T[cap]; }
    ~Stack() { delete[] data; }
    void push(const T& val)
    {
        if (top_ < capacity - 1)
            data[++top_] = val;
    }
    T pop() { return data[top_--]; }
    T& peek() { return data[top_]; }
    bool empty() const { return top_ == -1; }
    int size() const { return top_ + 1; }
};

// using min heap for shortet path (dijkstra)
template <typename T>
class MinHeap
{
    struct HeapNode
    {
        T val;
        int priority;
    };
    HeapNode* data;
    int size_;
    int capacity;

    void siftUp(int i)
    {
        while (i > 0)
        {
            int p = (i - 1) / 2;
            if (data[p].priority > data[i].priority)
            {
                HeapNode tmp = data[p];
                data[p] = data[i];
                data[i] = tmp;
                i = p;
            }
            else
                break;
        }
    }

    void siftDown(int i)
    {
        while (true)
        {
            int l = 2 * i + 1, r = 2 * i + 2, smallest = i;
            if (l < size_ && data[l].priority < data[smallest].priority)
                smallest = l;
            if (r < size_ && data[r].priority < data[smallest].priority)
                smallest = r;
            if (smallest != i)
            {
                HeapNode tmp = data[smallest];
                data[smallest] = data[i];
                data[i] = tmp;
                i = smallest;
            }
            else
                break;
        }
    }

public:
    MinHeap(int cap = 512) : size_(0), capacity(cap) { data = new HeapNode[cap]; }
    ~MinHeap() { delete[] data; }
    void insert(const T& val, int priority)
    {
        data[size_] = { val, priority };
        siftUp(size_++);
    }
    T extractMin()
    {
        T v = data[0].val;
        data[0] = data[--size_];
        if (size_)
            siftDown(0);
        return v;
    }
    int topPriority() const { return data[0].priority; }
    bool empty() const { return size_ == 0; }
};

// using max heap for feed and activiity ranking
template <typename T>
class MaxHeap
{
    struct HeapNode
    {
        T val;
        int priority;
    };
    HeapNode* data;
    int size_;
    int capacity;

    void siftUp(int i)
    {
        while (i > 0)
        {
            int p = (i - 1) / 2;
            if (data[p].priority < data[i].priority)
            {
                HeapNode tmp = data[p];
                data[p] = data[i];
                data[i] = tmp;
                i = p;
            }
            else
                break;
        }
    }

    void siftDown(int i)
    {
        while (true)
        {
            int l = 2 * i + 1, r = 2 * i + 2, largest = i;
            if (l < size_ && data[l].priority > data[largest].priority)
                largest = l;
            if (r < size_ && data[r].priority > data[largest].priority)
                largest = r;
            if (largest != i)
            {
                HeapNode tmp = data[largest];
                data[largest] = data[i];
                data[i] = tmp;
                i = largest;
            }
            else
                break;
        }
    }

public:
    MaxHeap(int cap = 512) : size_(0), capacity(cap) { data = new HeapNode[cap]; }
    ~MaxHeap() { delete[] data; }
    void insert(const T& val, int priority)
    {
        data[size_] = { val, priority };
        siftUp(size_++);
    }
    T extractMax()
    {
        T v = data[0].val;
        data[0] = data[--size_];
        if (size_)
            siftDown(0);
        return v;
    }
    int topPriority() const { return data[0].priority; }
    bool empty() const { return size_ == 0; }
    int size() const { return size_; }
};

// int to int mapping
class IntIntMap
{
    int* data;
    int capacity;
    int emptyValue;

public:
    IntIntMap(int cap = MAX_USERS, int emptyVal = -1) : capacity(cap), emptyValue(emptyVal)
    {
        data = new int[capacity];
        for (int i = 0; i < capacity; i++)
            data[i] = emptyValue;
    }

    IntIntMap(const IntIntMap& other) : capacity(other.capacity), emptyValue(other.emptyValue)
    {
        data = new int[capacity];
        for (int i = 0; i < capacity; i++)
            data[i] = other.data[i];
    }

    IntIntMap& operator=(const IntIntMap& other)
    {
        if (this == &other)
            return *this;
        delete[] data;
        capacity = other.capacity;
        emptyValue = other.emptyValue;
        data = new int[capacity];
        for (int i = 0; i < capacity; i++)
            data[i] = other.data[i];
        return *this;
    }

    ~IntIntMap() { delete[] data; }

    bool inRange(int key) const { return key >= 0 && key < capacity; }

    void set(int key, int value)
    {
        if (!inRange(key))
            return;
        data[key] = value;
    }

    int get(int key) const
    {
        if (!inRange(key))
            return emptyValue;
        return data[key];
    }

    void erase(int key)
    {
        if (!inRange(key))
            return;
        data[key] = emptyValue;
    }
};

// using link list for messagin queues
template <typename T>
class LinkedList
{
public:
    struct Node
    {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };
    Node* head;
    Node* tail;
    int size_;

    LinkedList() : head(nullptr), tail(nullptr), size_(0) {}

    // Deep copying to avoid double-free when moving lists around
    LinkedList(const LinkedList& other) : head(nullptr), tail(nullptr), size_(0)
    {
        Node* c = other.head;
        while (c)
        {
            pushBack(c->data);
            c = c->next;
        }
    }

    LinkedList& operator=(const LinkedList& other)
    {
        if (this == &other)
            return *this;
        clear();
        Node* c = other.head;
        while (c)
        {
            pushBack(c->data);
            c = c->next;
        }
        return *this;
    }

    ~LinkedList() { clear(); }

    void clear()
    {
        Node* c = head;
        while (c)
        {
            Node* n = c->next;
            delete c;
            c = n;
        }
        head = tail = nullptr;
        size_ = 0;
    }

    void pushBack(const T& val)
    {
        Node* n = new Node(val);
        if (!tail)
            head = tail = n;
        else
        {
            tail->next = n;
            tail = n;
        }
        size_++;
    }

    T popFront()
    {
        T v = head->data;
        Node* old = head;
        head = head->next;
        if (!head)
            tail = nullptr;
        delete old;
        size_--;
        return v;
    }

    bool empty() const { return size_ == 0; }
    int size() const { return size_; }
};

#endif