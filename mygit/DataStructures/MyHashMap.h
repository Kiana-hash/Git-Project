#ifndef MY_HASH_MAP_H
#define MY_HASH_MAP_H

#include <string>
#include "../Exceptions/DataStructureException.h"
#include "MyArrayList.h"

template <typename K, typename V>
class MyHashMap
{
private:
    enum Status { EMPTY, DELETED, FULL };

    struct Record
    {
        K key;
        V value;
        Status status;

        Record()
        {
             key = K();
             value = V();
            status = EMPTY;    
        }
    };

    Record* table;   
    int capacity;    
    int count;       
    int used;        

    unsigned int hashKey(const std::string& key) const
    {
        unsigned int h = 0;
        for (int i = 0; i < (int)key.size(); i++)
        {
            h = h * 31 + (unsigned char)key[i];
        }
        return h;
    }

    unsigned int hashKey(int key) const
    {
        return (unsigned int)key;
    }

    int hashfunc(const K& key) const
    {
        unsigned int cap = (unsigned int)capacity;
        return (int)(hashKey(key) % cap);
    }

    int search(const K& key) const
    {
        int pos = hashfunc(key);

        for (int i = 0; i < capacity; i++)
        {
            if (table[pos].status == EMPTY)
            {
                return -1;                
            }
            if (table[pos].status == FULL && table[pos].key == key)
            {
                return pos;
            }
            pos = (pos + 1) % capacity;   
        }
        return -1;
    }

    void insertNew(const K& key, const V& value)
    {
        int pos = hashfunc(key);

        while (table[pos].status == FULL)
        {
            pos = (pos + 1) % capacity;
        }

        if (table[pos].status == EMPTY)
        {
            used++;                        
        }

        table[pos].key = key;
        table[pos].value = value;
        table[pos].status = FULL;
        count++;
    }

    void rehash(int newCapacity)
    {
        Record* oldTable = table;
        int oldCapacity = capacity;

        table = new Record[newCapacity];
        capacity = newCapacity;
        count = 0;
        used = 0;

        for (int i = 0; i < oldCapacity; i++)
        {
            if (oldTable[i].status == FULL)
            {
                insertNew(oldTable[i].key, oldTable[i].value);
            }
        }

        delete[] oldTable;
    }

public:

    MyHashMap()
    {
        capacity = 16;
        count = 0;
        used = 0;
        table = new Record[capacity];
    }
    void copyFrom(const MyHashMap& other)
    {
        capacity = other.capacity;
        count = other.count;
        used = other.used;
        table = new Record[capacity];
        for (int i = 0; i < capacity; i++)
        {
            table[i] = other.table[i];
        }
    }

    MyHashMap(const MyHashMap& other)
    {
        copyFrom(other);
    }

    MyHashMap& operator=(const MyHashMap& other)
    {
        if (this != &other)
        {
            delete[] table;
            copyFrom(other);
        }
        return *this;
    }

    ~MyHashMap()
    {
        delete[] table;
    }

    void put(const K& key, const V& value)
    {
        int pos = search(key);
        if (pos != -1)
        {
            table[pos].value = value;      
            return;
        }

        if ((used + 1) * 4 > capacity * 3)
        {
            if ((count + 1) * 2 > capacity)
            {
                rehash(capacity * 2);      
            }
            else
            {
                rehash(capacity);         
            }
        }

        insertNew(key, value);
    }

    V& get(const K& key)
    {
        int pos = search(key);
        if (pos == -1)
        {
            throw DataStructureException("Key not found");
        }
        return table[pos].value;
    }

    const V& get(const K& key) const
    {
        int pos = search(key);
        if (pos == -1)
        {
            throw DataStructureException("Key not found");
        }
        return table[pos].value;
    }

    bool containsKey(const K& key) const
    {
        return search(key) != -1;
    }

    bool remove(const K& key)
    {
        int pos = search(key);
        if (pos == -1)
        {
            return false;
        }

        table[pos].status = DELETED;       
        count--;
        return true;
    }

    MyArrayList<K> keys() const
    {
        MyArrayList<K> result;
        for (int i = 0; i < capacity; i++)
        {
            if (table[i].status == FULL)
            {
                result.add(table[i].key);
            }
        }
        return result;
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
        for (int i = 0; i < capacity; i++)
        {
            table[i].status = EMPTY;
        }
        count = 0;
        used = 0;
    }
};

#endif
