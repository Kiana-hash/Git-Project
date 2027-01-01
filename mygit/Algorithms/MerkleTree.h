#ifndef MERKLE_TREE_H
#define MERKLE_TREE_H

#include <string>
#include "Hasher.h"
#include "../DataStructures/MyArrayList.h"

class MerkleTree
{
private:
    Hasher hasher;
    MyArrayList<MyArrayList<std::string>> levels;

    bool sameNode(const MerkleTree& other, int level, int index) const
    {
        if (level >= other.levels.size() || index >= other.levels.get(level).size())
        {
            return false;
        }
        return levels.get(level).get(index) == other.levels.get(level).get(index);
    }

    void compare(const MerkleTree& old, int level, int index, MyArrayList<int>& changed) const
    {
        if (index >= levels.get(level).size())
        {
            return;                         
        }
        if (sameNode(old, level, index))
        {
            return;                      
        }
        if (level == 0)
        {
            changed.add(index + 1);            
            return;
        }
        compare(old, level - 1, index * 2, changed);
        compare(old, level - 1, index * 2 + 1, changed);
    }

public:
    void build(const std::string& content, int blockSize)
    {
        levels.clear();

        MyArrayList<std::string> leaves;
        for (int start = 0; start < (int)content.size(); start += blockSize)
        {
            leaves.add(hasher.sha1(content.substr(start, blockSize)));
        }
        if (leaves.isEmpty())
        {
            return;                            
        }
        levels.add(leaves);

        while (levels.get(levels.size() - 1).size() > 1)
        {
            MyArrayList<std::string> below = levels.get(levels.size() - 1);
            MyArrayList<std::string> above;

            for (int i = 0; i < below.size(); i += 2)
            {
                if (i + 1 < below.size())
                {
                    above.add(hasher.sha1(below.get(i) + below.get(i + 1)));
                }
                else
                {
                    above.add(below.get(i));  
                }
            }
            levels.add(above);
        }
    }

    int getBlockCount() const
    {
        if (levels.isEmpty())
        {
            return 0;
        }
        return levels.get(0).size();
    }

    std::string getRootHash() const
    {
        if (levels.isEmpty())
        {
            return hasher.sha1("");
        }
        return levels.get(levels.size() - 1).get(0);
    }

    MyArrayList<int> findChangedBlocks(const MerkleTree& old) const
    {
        MyArrayList<int> changed;
        if (!levels.isEmpty())
        {
            compare(old, levels.size() - 1, 0, changed);
        }
        return changed;
    }
};

#endif
