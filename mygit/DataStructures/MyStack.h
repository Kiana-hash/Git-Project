#ifndef MY_STACK_H
#define MY_STACK_H

#include "MyArrayList.h"
#include "../Exceptions/DataStructureException.h"

template <typename T>
class MyStack
{
private:
    MyArrayList<T> items;

public:
    void push(const T& value)
    {
        items.add(value);
    }

    const T& top() const
    {
        if (items.isEmpty())
        {
            throw DataStructureException("The stack is empty");
        }
        return items.get(items.size() - 1);
    }

    T pop()
    {
        T value = top();
        items.removeAt(items.size() - 1);
        return value;
    }

    bool isEmpty() const
    {
        return items.isEmpty();
    }

    int size() const
    {
        return items.size();
    }
};

#endif
