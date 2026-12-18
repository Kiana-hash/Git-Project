#ifndef MY_LINKED_LIST_H
#define MY_LINKED_LIST_H

#include "../Exceptions/DataStructureException.h"

template <typename T>
class MyLinkedList
{
public:
    struct Node
    {
        T value;
        Node* prev;   
        Node* next;  

        Node(const T& v)
        {
            value = v;
            prev = nullptr;
            next = nullptr;
        }
    };

private:
    Node* head;
    Node* tail;
    int count;

public:
   
    MyLinkedList()
    {
        head = nullptr;
        tail = nullptr;
        count = 0;
    }

    MyLinkedList(const MyLinkedList& other)
    {
        head = nullptr;
        tail = nullptr;
        count = 0;

        Node* current = other.head;
        while (current != nullptr)
        {
            addLast(current->value);
            current = current->next;
        }
    }

    MyLinkedList& operator=(const MyLinkedList& other)
    {
        if (this != &other)
        {
            clear();

            Node* current = other.head;
            while (current != nullptr)
            {
                addLast(current->value);
                current = current->next;
            }
        }
        return *this;
    }

    ~MyLinkedList()
    {
        clear();
    }

    void addLast(const T& value)
    {
        Node* newNode = new Node(value);

        if (tail == nullptr)          
        {
            head = newNode;
            tail = newNode;
        }
        else
        {
            newNode->prev = tail;
            tail->next = newNode;
            tail = newNode;
        }
        count++;
    }

    void addFirst(const T& value)
    {
        Node* newNode = new Node(value);

        if (head == nullptr)          
        {
            head = newNode;
            tail = newNode;
        }
        else
        {
            newNode->next = head;
            head->prev = newNode;
            head = newNode;
        }
        count++;
    }

    void removeFirst()
    {
        if (head == nullptr)
        {
            throw DataStructureException("Cannot remove from an empty list");
        }

        Node* oldHead = head;
        head = head->next;

        if (head == nullptr)          
        {
            tail = nullptr;
        }
        else
        {
            head->prev = nullptr;
        }

        delete oldHead;
        count--;
    }

    void removeLast()
    {
        if (tail == nullptr)
        {
            throw DataStructureException("Cannot remove from an empty list");
        }

        Node* oldTail = tail;
        tail = tail->prev;

        if (tail == nullptr)          
        {
            head = nullptr;
        }
        else
        {
            tail->next = nullptr;
        }

        delete oldTail;
        count--;
    }
    
    void checkIndex(int index) const
    {
        if (index < 0 || index >= count)
        {
            throw DataStructureException("Index out of range: " + std::to_string(index));
        }
    }

    Node* findNode(int index) const
    {
        checkIndex(index);

        Node* current;
        if (index < count / 2)
        {
            current = head;
            for (int i = 0; i < index; i++)
            {
                current = current->next;
            }
        }
        else
        {
            current = tail;
            for (int i = count - 1; i > index; i--)
            {
                current = current->prev;
            }
        }
        return current;
    }

    T& getFirst()
    {
        if (head == nullptr)
        {
            throw DataStructureException("The list is empty");
        }
        return head->value;
    }

    T& getLast()
    {
        if (tail == nullptr)
        {
            throw DataStructureException("The list is empty");
        }
        return tail->value;
    }

    T& get(int index)
    {
        return findNode(index)->value;
    }

    const T& get(int index) const
    {
        return findNode(index)->value;
    }

    Node* getHead() const
    {
        return head;
    }

    Node* getTail() const
    {
        return tail;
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
        while (head != nullptr)
        {
            Node* next = head->next;
            delete head;
            head = next;
        }
        tail = nullptr;
        count = 0;
    }
};

#endif
