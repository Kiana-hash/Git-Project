#ifndef BST_H
#define BST_H

#include "../Exceptions/DataStructureException.h"
#include "MyArrayList.h"

template <typename K, typename V>
class BST
{
private:
    
    struct Node
    {
        K key;
        V value;
        Node* left;
        Node* right;

        Node(const K& k, const V& v)
        {
            key = k;
            value = v;
            left = nullptr;
            right = nullptr;
        }
    };

    Node* root;
    int count;

    Node* findNode(const K& key) const
    {
        Node* current = root;
        while (current != nullptr)
        {
            if (key < current->key)
            {
                current = current->left;
            }
            else if (current->key < key)
            {
                current = current->right;
            }
            else
            {
                return current;      
            }
        }
        return nullptr;
    }

    Node* findMin(Node* node) const
    {
        while (node->left != nullptr)
        {
            node = node->left;
        }
        return node;
    }

    Node* removeFrom(Node* node, const K& key, bool& removed)
    {
        if (node == nullptr)
        {
            return nullptr;                             
        }

        if (key < node->key)
        {
            node->left = removeFrom(node->left, key, removed);
        }
        else if (node->key < key)
        {
            node->right = removeFrom(node->right, key, removed);
        }
        else
        {
            removed = true;

            if (node->left == nullptr)                   
            {
                Node* rightChild = node->right;
                delete node;
                return rightChild;
            }
            if (node->right == nullptr)                  
            {
                Node* leftChild = node->left;
                delete node;
                return leftChild;
            }

            Node* smallest = findMin(node->right);
            K smallestKey = smallest->key;
            node->key = smallestKey;
            node->value = smallest->value;
            bool notUsed = false;
            node->right = removeFrom(node->right, smallestKey, notUsed);
        }
        return node;
    }

    void fillKeys(Node* node, MyArrayList<K>& result) const
    {
        if (node == nullptr)
        {
            return;
        }
        fillKeys(node->left, result);
        result.add(node->key);
        fillKeys(node->right, result);
    }

    void fillValues(Node* node, MyArrayList<V>& result) const
    {
        if (node == nullptr)
        {
            return;
        }
        fillValues(node->left, result);
        result.add(node->value);
        fillValues(node->right, result);
    }

    int heightOf(Node* node) const
    {
        if (node == nullptr)
        {
            return 0;
        }
        int leftHeight = heightOf(node->left);
        int rightHeight = heightOf(node->right);
        if (leftHeight > rightHeight)
        {
            return leftHeight + 1;
        }
        return rightHeight + 1;
    }

    Node* copyTree(Node* node) const
    {
        if (node == nullptr)
        {
            return nullptr;
        }
        Node* newNode = new Node(node->key, node->value);
        newNode->left = copyTree(node->left);
        newNode->right = copyTree(node->right);
        return newNode;
    }

    void destroy(Node* node)
    {
        if (node == nullptr)
        {
            return;
        }
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
  
    BST()
    {
        root = nullptr;
        count = 0;
    }

    BST(const BST& other)
    {
        root = copyTree(other.root);
        count = other.count;
    }

    BST& operator=(const BST& other)
    {
        if (this != &other)
        {
            destroy(root);
            root = copyTree(other.root);
            count = other.count;
        }
        return *this;
    }

    ~BST()
    {
        destroy(root);
    }

    void put(const K& key, const V& value)
    {
        if (root == nullptr)
        {
            root = new Node(key, value);
            count = 1;
            return;
        }

        Node* current = root;
        while (true)
        {
            if (key < current->key)
            {
                if (current->left == nullptr)
                {
                    current->left = new Node(key, value);
                    count++;
                    return;
                }
                current = current->left;
            }
            else if (current->key < key)
            {
                if (current->right == nullptr)
                {
                    current->right = new Node(key, value);
                    count++;
                    return;
                }
                current = current->right;
            }
            else
            {
                current->value = value;      
                return;
            }
        }
    }

    V& get(const K& key)
    {
        Node* node = findNode(key);
        if (node == nullptr)
        {
            throw DataStructureException("Key not found");
        }
        return node->value;
    }

    const V& get(const K& key) const
    {
        Node* node = findNode(key);
        if (node == nullptr)
        {
            throw DataStructureException("Key not found");
        }
        return node->value;
    }

    bool containsKey(const K& key) const
    {
        return findNode(key) != nullptr;
    }

    bool remove(const K& key)
    {
        bool removed = false;
        root = removeFrom(root, key, removed);
        if (removed)
        {
            count--;
        }
        return removed;
    }

    MyArrayList<K> keys() const
    {
        MyArrayList<K> result;
        fillKeys(root, result);
        return result;
    }

    MyArrayList<V> values() const
    {
        MyArrayList<V> result;
        fillValues(root, result);
        return result;
    }

    int height() const
    {
        return heightOf(root);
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
        destroy(root);
        root = nullptr;
        count = 0;
    }
};

#endif
