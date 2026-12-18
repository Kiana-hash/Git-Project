#ifndef MY_ARRAY_LIST_H
#define MY_ARRAY_LIST_H

#include <string>
#include "../Exceptions/DataStructureException.h"

template <typename T>
class MyArrayList
{
private:
    T* data;      
    int count;     
    int capacity;  

    void grow()
    {
        int newCapacity = capacity * 2;
        T* newData = new T[newCapacity];
        for (int i = 0; i < count; i++)
        {
            newData[i] = data[i];
        }
        delete[] data;          
        data = newData;
        capacity = newCapacity;
    }


public:

    MyArrayList()
    {
        capacity = 4;
        count = 0;
        data = new T[capacity];
    }

    MyArrayList(const MyArrayList& other)
    {
        capacity = other.capacity;
        count = other.count;
        data = new T[capacity];
        for (int i = 0; i < count; i++) 
            data[i] = other.data[i];
        
    }

    MyArrayList& operator=(const MyArrayList& other)
    {
        if (this != &other)
        {        
            delete[] data;            
            capacity = other.capacity;
            count = other.count;
            data = new T[capacity];
            for (int i = 0; i < count; i++) 
                data[i] = other.data[i];
            
        }
        return *this;
    }

    ~MyArrayList()
    {
        delete[] data;
    }

    void add(const T& value)
    {
        if (count == capacity) 
            grow();
        
        data[count] = value;
        count++;
    }

    void insert(int index, const T& value)
    {
        if (index < 0 || index > count) 
            throw DataStructureException("Index out of range: " + std::to_string(index));
        
        if (count == capacity) 
            grow();
        
        for (int i = count; i > index; i--) 
            data[i] = data[i - 1];
        
        data[index] = value;
        count++;
    }

    void checkIndex(int index) const
    {
        if (index < 0 || index >= count)
        {
            throw DataStructureException("Index out of range: " + std::to_string(index));
        }
    }

    void removeAt(int index)
    {
        checkIndex(index);
        for (int i = index; i < count - 1; i++) 
            data[i] = data[i + 1];
        
        count--;
    }

    T& get(int index)
    {
        checkIndex(index);
        return data[index];
    }

    const T& get(int index) const
    {
        checkIndex(index);
        return data[index];
    }

    void set(int index, const T& value)
    {
        checkIndex(index);
        data[index] = value;
    }

    int indexOf(const T& value) const
    {
        for (int i = 0; i < count; i++)
        {
            if (data[i] == value) 
                return i;
        }
        return -1;
    }

    bool contains(const T& value) const
    {
        return indexOf(value) != -1;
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
