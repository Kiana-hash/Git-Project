#ifndef BRANCH_TREE_H
#define BRANCH_TREE_H

#include <string>
#include "../Exceptions/DataStructureException.h"
#include "MyArrayList.h"
#include "MyLinkedList.h"
#include "MyHashMap.h"

class BranchTree
{
private:
    
    struct Node
    {
        std::string name;
        Node* parent;                       
        std::string forkCommitId;          
        MyLinkedList<std::string> commits;  
        MyArrayList<Node*> children;        

        Node(const std::string& n)
        {
            name = n;
            parent = nullptr;
            forkCommitId = "";
        }
    };

    Node* root;
    MyHashMap<std::string, Node*> nodes;    

    Node* getNode(const std::string& name) const
    {
        if (!nodes.containsKey(name))
        {
            throw DataStructureException("Branch not found: " + name);
        }
        return nodes.get(name);
    }

    void fillNames(Node* node, MyArrayList<std::string>& result) const
    {
        result.add(node->name);
        for (int i = 0; i < node->children.size(); i++)
        {
            fillNames(node->children.get(i), result);
        }
    }

public:

    BranchTree()
    {
        root = nullptr;
    }

    Node* copyNode(Node* source, Node* newParent)
    {
        Node* newNode = new Node(source->name);
        newNode->parent = newParent;
        newNode->forkCommitId = source->forkCommitId;
        newNode->commits = source->commits;             
        nodes.put(newNode->name, newNode);

        for (int i = 0; i < source->children.size(); i++)
        {
            newNode->children.add(copyNode(source->children.get(i), newNode));
        }
        return newNode;
    }

    void copyFrom(const BranchTree& other)
    {
        root = nullptr;
        if (other.root != nullptr)
        {
            root = copyNode(other.root, nullptr);
        }
    }

    BranchTree(const BranchTree& other)
    {
        copyFrom(other);
    }

    BranchTree& operator=(const BranchTree& other)
    {
        if (this != &other)
        {
            clear();
            copyFrom(other);
        }
        return *this;
    }

    ~BranchTree()
    {
        clear();
    }

    void addBranch(const std::string& name, const std::string& parentName, const std::string& forkCommitId)
    {
        if (name.empty())
        {
            throw DataStructureException("Branch name cannot be empty");
        }
        if (nodes.containsKey(name))
        {
            throw DataStructureException("Branch already exists: " + name);
        }

        if (parentName.empty())
        {
            if (root != nullptr)
            {
                throw DataStructureException("The tree already has a root branch");
            }
            root = new Node(name);
            nodes.put(name, root);
        }
        else
        {
            Node* parentNode = getNode(parentName);     

            Node* newNode = new Node(name);
            newNode->parent = parentNode;
            newNode->forkCommitId = forkCommitId;
            parentNode->children.add(newNode);
            nodes.put(name, newNode);
        }
    }

    bool containsBranch(const std::string& name) const
    {
        return nodes.containsKey(name);
    }

    void addCommit(const std::string& branchName, const std::string& commitId)
    {
        getNode(branchName)->commits.addLast(commitId);
    }

    const MyLinkedList<std::string>& getCommits(const std::string& branchName) const
    {
        return getNode(branchName)->commits;
    }

    std::string getParentName(const std::string& branchName) const
    {
        Node* node = getNode(branchName);
        if (node->parent == nullptr)
        {
            return "";
        }
        return node->parent->name;
    }

    std::string getForkCommitId(const std::string& branchName) const
    {
        return getNode(branchName)->forkCommitId;
    }

    MyArrayList<std::string> getChildNames(const std::string& branchName) const
    {
        Node* node = getNode(branchName);
        MyArrayList<std::string> result;
        for (int i = 0; i < node->children.size(); i++)
        {
            result.add(node->children.get(i)->name);
        }
        return result;
    }

    MyArrayList<std::string> getBranchNames() const
    {
        MyArrayList<std::string> result;
        if (root != nullptr)
        {
            fillNames(root, result);
        }
        return result;
    }

    int size() const
    {
        return nodes.size();
    }

    bool isEmpty() const
    {
        return nodes.size() == 0;
    }

    void clear()
    {
        MyArrayList<std::string> names = nodes.keys();
        for (int i = 0; i < names.size(); i++)
        {
            delete nodes.get(names.get(i));
        }
        nodes.clear();
        root = nullptr;
    }
};

#endif
