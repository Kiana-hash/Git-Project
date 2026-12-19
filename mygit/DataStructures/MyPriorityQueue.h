#ifndef MY_PRIORITY_QUEUE_H
#define MY_PRIORITY_QUEUE_H

#include "../Exceptions/DataStructureException.h"

template <typename T>
class MyPriorityQueue
{
private:
    T* a;           
    int count;      
    int capacity;   

    int parent(int i) const
    {
        return (i - 1) / 2;
    }

    int left(int i) const
    {
        return 2 * i + 1;
    }

    int right(int i) const
    {
        return 2 * i + 2;
    }

    bool higherPriority(const T& x, const T& y) const
    {
        return y < x;
    }

    void grow()
    {
        int newCapacity = capacity * 2;
        T* newArray = new T[newCapacity];
        for (int i = 0; i < count; i++)
        {
            newArray[i] = a[i];
        }
        delete[] a;
        a = newArray;
        capacity = newCapacity;
    }
    
public:

    MyPriorityQueue()
    {
        capacity = 8;
        count = 0;
        a = new T[capacity];
    }

    void copyFrom(const MyPriorityQueue& other)
    {
        capacity = other.capacity;
        count = other.count;
        a = new T[capacity];
        for (int i = 0; i < count; i++)
        {
            a[i] = other.a[i];
        }
    }

    MyPriorityQueue(const MyPriorityQueue& other)
    {
        copyFrom(other);
    }

    MyPriorityQueue& operator=(const MyPriorityQueue& other)
    {
        if (this != &other)
        {
            delete[] a;
            copyFrom(other);
        }
        return *this;
    }

    ~MyPriorityQueue()
    {
        delete[] a;
    }

    void swapValues(T& x, T& y)
    {
        T temp = x;
        x = y;
        y = temp;
    }

    void heapify(int i)
    {
        int l = left(i);
        int r = right(i);

        int best = i;

        if (l < count && higherPriority(a[l], a[best]))
        {
            best = l;
        }
        if (r < count && higherPriority(a[r], a[best]))
        {
            best = r;
        }

        if (best != i)
        {
            swapValues(a[i], a[best]);
            heapify(best);
        }
    }

    void add(const T& item)
    {
        if (count == capacity)
        {
            grow();
        }

        int i = count;
        count++;
        a[i] = item;                      

        while (i != 0 && higherPriority(a[i], a[parent(i)]))
        {
            swapValues(a[i], a[parent(i)]);
            i = parent(i);
        }
    }

    const T& getRoot() const
    {
        if (count == 0)
        {
            throw DataStructureException("The priority queue is empty");
        }
        return a[0];
    }

    T extractRoot()
    {
        if (count == 0)
        {
            throw DataStructureException("The priority queue is empty");
        }

        T root = a[0];

        a[0] = a[count - 1];              
        count--;

        if (count > 0)
        {
            heapify(0);                
        }
        return root;
    }

    int size() const
    {
        return count;
    }

    bool isEmpty() const
    {
        return count == 0;
    }

    void clear()
    {
        count = 0;
    }
};

#endif
