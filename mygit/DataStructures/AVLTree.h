#ifndef AVL_TREE_H
#define AVL_TREE_H

#include "../Exceptions/DataStructureException.h"
#include "MyArrayList.h"

template <typename K, typename V>
class AVLTree
{
private:
    struct Node
    {
        K key;
        V value;
        Node* left;
        Node* right;
        int height;     

        Node(const K& k, const V& v)
        {
            key = k;
            value = v;
            left = nullptr;
            right = nullptr;
            height = 1;
        }
    };

    Node* root;
    int count;

    int heightOf(Node* node) const
    {
        if (node == nullptr)
        {
            return 0;
        }
        return node->height;
    }

    void updateHeight(Node* node)
    {
        int leftHeight = heightOf(node->left);
        int rightHeight = heightOf(node->right);

        if (leftHeight > rightHeight)
        {
            node->height = leftHeight + 1;
        }
        else
        {
            node->height = rightHeight + 1;
        }
    }

    int balanceFactor(Node* node) const
    {
        return heightOf(node->left) - heightOf(node->right);
    }

    Node* rotateRight(Node* y)
    {
        Node* x = y->left;
        Node* middle = x->right;

        x->right = y;
        y->left = middle;

        updateHeight(y);      
        updateHeight(x);
        return x;           
    }

    Node* rotateLeft(Node* x)
    {
        Node* y = x->right;
        Node* middle = y->left;

        y->left = x;
        x->right = middle;

        updateHeight(x);
        updateHeight(y);
        return y;
    }

    Node* rebalance(Node* node)
    {
        updateHeight(node);
        int balance = balanceFactor(node);

        if (balance > 1)                            
        {
            if (balanceFactor(node->left) < 0)        
            {
                node->left = rotateLeft(node->left);
            }
            return rotateRight(node);                
        }

        if (balance < -1)                             
        {
            if (balanceFactor(node->right) > 0)       
            {
                node->right = rotateRight(node->right);
            }
            return rotateLeft(node);                 
        }

        return node;                                 
    }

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

    Node* insertInto(Node* node, const K& key, const V& value, bool& added)
    {
        if (node == nullptr)
        {
            added = true;
            return new Node(key, value);
        }

        if (key < node->key)
        {
            node->left = insertInto(node->left, key, value, added);
        }
        else if (node->key < key)
        {
            node->right = insertInto(node->right, key, value, added);
        }
        else
        {
            node->value = value;          
            return node;
        }

        return rebalance(node);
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

        return rebalance(node);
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

    Node* copyTree(Node* node) const
    {
        if (node == nullptr)
        {
            return nullptr;
        }
        Node* newNode = new Node(node->key, node->value);
        newNode->height = node->height;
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
   
    AVLTree()
    {
        root = nullptr;
        count = 0;
    }

    AVLTree(const AVLTree& other)
    {
        root = copyTree(other.root);
        count = other.count;
    }

    AVLTree& operator=(const AVLTree& other)
    {
        if (this != &other)
        {
            destroy(root);
            root = copyTree(other.root);
            count = other.count;
        }
        return *this;
    }

    ~AVLTree()
    {
        destroy(root);
    }

    void put(const K& key, const V& value)
    {
        bool added = false;
        root = insertInto(root, key, value, added);
        if (added)
        {
            count++;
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
