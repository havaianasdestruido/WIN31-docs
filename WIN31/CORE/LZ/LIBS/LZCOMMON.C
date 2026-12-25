/*
** lzcommon.c - Routines common to LZ compression / expansion.
**
** Author:  DavidDi
*/


// Headers
///////////

#include "common.h"
#include "buffers.h"
#include "lzcommon.h"


// Globals
///////////

int iCurMatch,          // index of longest match (set by LZInsertNode())
    cbCurMatch;         // length of longest match (set by LZInsertNode())

static int leftChild[RING_BUF_LEN + 1],      // parents and left and right
           rightChild[RING_BUF_LEN + 257],   // children that make up the
           parent[RING_BUF_LEN + 1];         // binary search trees


/*
** void LZInitTree(void);
**
** Initializes trees used in LZ compression.
**
** Arguments:  none
**
** Returns:    void
**
** Globals:    RightChild[] and Parent[] arrays reset to NIL to begin
**             encoding.
*/
void LZInitTree(void)
{
   int i;

/*
** For i = 0 to RING_BUF_LEN - 1, rightChild[i] and leftChild[i] will be the
** right and left children of node i.  These nodes need not be initialized.
** Also, parent[i] is the parent of node i.  These are initialized to
** NIL (= N), which stands for 'not used.'
** For i = 0 to 255, rightChild[RING_BUF_LEN + i + 1] is the root of the tree
** for strings that begin with character i.  These are initialized to NIL.
** n.b., there are 256 trees.
*/
   for (i = RING_BUF_LEN + 1; i <= RING_BUF_LEN + 256; i++)
      rightChild[i] = NIL;

   for (i = 0; i < RING_BUF_LEN; i++)
      parent[i] = NIL;

   return;
}


/*
** void LZInsertNode(int nodeToInsert, BOOL bDoArithmeticInsert);
**
** Inserts a new tree into the forest.  Inserts string of length
** cbMaxMatchLen, rgbyteRingBuf[r..r + cbMaxMatchLen - 1], into one of the trees
** (rgbyteRingBuf[r]'th tree).
**
** Arguments:  nodeToInsert        - start of string in ring buffer to insert
**                                   (also, associated tree root)
**             bDoArithmeticInsert - flag for performing regular LZ node
**                                   insertion or arithmetic encoding node
**                                   insertion
**
** Returns:    void
**
** Globals:    cbCurMatch - set to length of longest match
**             iCurMatch  - set to start index of longest matching string in
**                          ring buffer
**
** N.b., if cbCurMatch == cbMaxMatchLen, we remove the old node in favor of
** the new one, since the old node will be deleted sooner.
*/
void LZInsertNode(int nodeToInsert, BOOL bDoArithmeticInsert)
{
   int  i, p, cmp, temp;
   BYTE FAR *key;

   cmp = 1;
   key = &rgbyteRingBuf[nodeToInsert];
   p = RING_BUF_LEN + 1 + key[0];

   rightChild[nodeToInsert] = leftChild[nodeToInsert] = NIL;
   cbCurMatch = 0;

   FOREVER
   {
      if (cmp >= 0)
      {
         if (rightChild[p] != NIL)
            p = rightChild[p];
         else
         {
            rightChild[p] = nodeToInsert;
            parent[nodeToInsert] = p;
            return;
         }
      }
      else
      {
         if (leftChild[p] != NIL)
            p = leftChild[p];
         else
         {
            leftChild[p] = nodeToInsert;
            parent[nodeToInsert] = p;
            return;
         }
      }

      for (i = 1; i < cbMaxMatchLen; i++)
         if ((cmp = key[i] - rgbyteRingBuf[p + i]) != 0)
            break;

      if (bDoArithmeticInsert == TRUE)
      {
         // Do node insertion for arithmetic encoding.
         if (i > MAX_LITERAL_LEN)
         {
            if (i > cbCurMatch)
            {
               iCurMatch = (nodeToInsert - p) & (RING_BUF_LEN - 1);
               if ((cbCurMatch = i) >= cbMaxMatchLen)
                  break;
            }
            else if (i == cbCurMatch)
            {
               if ((temp = (nodeToInsert - p) & (RING_BUF_LEN - 1)) < iCurMatch)
                  iCurMatch = temp;
            }
         }
      }
      else
      {
         // Do node insertion for LZ.
         if (i > cbCurMatch)
         {
            iCurMatch = p;
            if ((cbCurMatch = i) >= cbMaxMatchLen)
               break;
         }
      }
   }

   parent[nodeToInsert] = parent[p];
   leftChild[nodeToInsert] = leftChild[p];
   rightChild[nodeToInsert] = rightChild[p];

   parent[leftChild[p]] = nodeToInsert;
   parent[rightChild[p]] = nodeToInsert;

   if (rightChild[parent[p]] == p)
      rightChild[parent[p]] = nodeToInsert;
   else
      leftChild[parent[p]] = nodeToInsert;

   // Remove p.
   parent[p] = NIL;
   return;
}


/*
** void LZDeleteNode(int nodeToDelete);
**
** Delete a tree from the forest.
**
** Arguments:  nodeToDelete - tree to delete from forest
**
** Returns:    void
**
** Globals:    Parent[], RightChild[], and LeftChild[] updated to reflect the
**             deletion of nodeToDelete.
*/
void LZDeleteNode(int nodeToDelete)
{
   int  q;

   if (parent[nodeToDelete] == NIL)
      // Tree nodeToDelete is not in the forest.
      return;

   if (rightChild[nodeToDelete] == NIL)
      q = leftChild[nodeToDelete];
   else if (leftChild[nodeToDelete] == NIL)
      q = rightChild[nodeToDelete];
   else
   {
      q = leftChild[nodeToDelete];
      if (rightChild[q] != NIL)
      {
         do
         {
            q = rightChild[q];
         } while (rightChild[q] != NIL);

         rightChild[parent[q]] = leftChild[q];
         parent[leftChild[q]] = parent[q];
         leftChild[q] = leftChild[nodeToDelete];
         parent[leftChild[nodeToDelete]] = q;
      }
      rightChild[q] = rightChild[nodeToDelete];
      parent[rightChild[nodeToDelete]] = q;
   }
   parent[q] = parent[nodeToDelete];

   if (rightChild[parent[nodeToDelete]] == nodeToDelete)
      rightChild[parent[nodeToDelete]] = q;
   else
      leftChild[parent[nodeToDelete]] = q;

   // Remove nodeToDelete.
   parent[nodeToDelete] = NIL;
   return;
}

