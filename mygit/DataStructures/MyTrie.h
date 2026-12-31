#ifndef MY_TRIE_H
#define MY_TRIE_H

#include <string>
#include "MyArrayList.h"

class MyTrie
{
private:
    static const int ALPHABET_SIZE = 38;

    struct Node
    {
        Node* children[ALPHABET_SIZE];
        MyArrayList<std::string> commitIds;
        MyArrayList<std::string> branchNames;

        Node()
        {
            for (int i = 0; i < ALPHABET_SIZE; i++)
            {
                children[i] = nullptr;
            }
        }
    };

    Node* root;

    char toLower(char c) const
    {
        if (c >= 'A' && c <= 'Z')
        {
            return c - 'A' + 'a';
        }
        return c;
    }

    int indexOf(char c) const
    {
        c = toLower(c);

        if (c >= 'a' && c <= 'z')
        {
            return c - 'a';
        }
        if (c >= '0' && c <= '9')
        {
            return 26 + c - '0';
        }
        if (c == '-')
        {
            return 36;
        }
        if (c == '_')
        {
            return 37;
        }
        return -1;
    }

    bool isWordCharacter(char c) const
    {
        return indexOf(c) != -1;
    }

    Node* getOrCreateChild(Node* node, char c)
    {
        int index = indexOf(c);
        if (index == -1)
        {
            return nullptr;
        }

        if (node->children[index] == nullptr)
        {
            node->children[index] = new Node();
        }
        return node->children[index];
    }

    const Node* findPrefixNode(const std::string& prefix) const
    {
        const Node* current = root;

        for (int i = 0; i < (int)prefix.size(); i++)
        {
            if (!isWordCharacter(prefix[i]))
            {
                return nullptr;
            }

            int index = indexOf(prefix[i]);
            if (index == -1 || current->children[index] == nullptr)
            {
                return nullptr;
            }
            current = current->children[index];
        }

        return current;
    }

    void insertWord(const std::string& word, const std::string& commitId)
    {
        if (word.empty() || commitId.empty())
        {
            return;
        }

        Node* current = root;
        for (int i = 0; i < (int)word.size(); i++)
        {
            if (!isWordCharacter(word[i]))
            {
                return;
            }

            current = getOrCreateChild(current, word[i]);
            if (current == nullptr)
            {
                return;
            }
        }

        if (!current->commitIds.contains(commitId))
        {
            current->commitIds.add(commitId);
        }
    }

    void collectCommitIds(const Node* node, MyArrayList<std::string>& result) const
    {
        if (node == nullptr)
        {
            return;
        }

        for (int i = 0; i < node->commitIds.size(); i++)
        {
            const std::string& id = node->commitIds.get(i);
            if (!result.contains(id))
            {
                result.add(id);
            }
        }

        for (int i = 0; i < ALPHABET_SIZE; i++)
        {
            if (node->children[i] != nullptr)
            {
                collectCommitIds(node->children[i], result);
            }
        }
    }

    void collectBranchNames(const Node* node, MyArrayList<std::string>& result) const
    {
        if (node == nullptr)
        {
            return;
        }

        for (int i = 0; i < node->branchNames.size(); i++)
        {
            const std::string& name = node->branchNames.get(i);
            if (!result.contains(name))
            {
                result.add(name);
            }
        }

        for (int i = 0; i < ALPHABET_SIZE; i++)
        {
            if (node->children[i] != nullptr)
            {
                collectBranchNames(node->children[i], result);
            }
        }
    }

    void destroy(Node* node)
    {
        if (node == nullptr)
        {
            return;
        }

        for (int i = 0; i < ALPHABET_SIZE; i++)
        {
            destroy(node->children[i]);
        }
        delete node;
    }

    Node* copyNode(const Node* source)
    {
        if (source == nullptr)
        {
            return nullptr;
        }

        Node* copied = new Node();
        copied->commitIds = source->commitIds;
        copied->branchNames = source->branchNames;

        for (int i = 0; i < ALPHABET_SIZE; i++)
        {
            copied->children[i] = copyNode(source->children[i]);
        }
        return copied;
    }

public:
    MyTrie()
    {
        root = new Node();
    }

    MyTrie(const MyTrie& other)
    {
        root = copyNode(other.root);
    }

    MyTrie& operator=(const MyTrie& other)
    {
        if (this != &other)
        {
            destroy(root);
            root = copyNode(other.root);
        }
        return *this;
    }

    ~MyTrie()
    {
        destroy(root);
    }

    void addCommitMessage(const std::string& message, const std::string& commitId)
    {
        std::string word = "";

        for (int i = 0; i < (int)message.size(); i++)
        {
            if (isWordCharacter(message[i]))
            {
                word += toLower(message[i]);
            }
            else if (!word.empty())
            {
                insertWord(word, commitId);
                word = "";
            }
        }

        if (!word.empty())
        {
            insertWord(word, commitId);
        }
    }

    void addBranchName(const std::string& branchName)
    {
        if (branchName.empty())
        {
            return;
        }

        Node* current = root;
        for (int i = 0; i < (int)branchName.size(); i++)
        {
            if (!isWordCharacter(branchName[i]))
            {
                return;
            }

            current = getOrCreateChild(current, branchName[i]);
            if (current == nullptr)
            {
                return;
            }
        }

        if (!current->branchNames.contains(branchName))
        {
            current->branchNames.add(branchName);
        }
    }

    MyArrayList<std::string> findCommitIds(const std::string& prefix) const
    {
        MyArrayList<std::string> result;
        const Node* node = findPrefixNode(prefix);
        if (node != nullptr)
        {
            collectCommitIds(node, result);
        }
        return result;
    }

    MyArrayList<std::string> findBranchNames(const std::string& prefix) const
    {
        MyArrayList<std::string> result;
        const Node* node = findPrefixNode(prefix);
        if (node != nullptr)
        {
            collectBranchNames(node, result);
        }
        return result;
    }

    void clear()
    {
        destroy(root);
        root = new Node();
    }
};

#endif
