//
//  smm_database.c
//  Sookmyung Marble
//

#include "smm_common.h"
#include "smm_database.h"

#define LIST_END            -1
#define MAX_LIST            (LISTNO_OFFSET_GRADE + MAX_PLAYER)

typedef struct node {
    int index;      // index of the node
    void* obj;      // object data
    void* next;     // pointer to the next
    void* prev;     // pointer to the prev
} node_t;

static node_t* list_database[MAX_LIST];
static node_t* listPtr[MAX_LIST];
static int list_cnt[MAX_LIST];

static node_t* genNode(void)
{
    node_t* ndPtr = (node_t*)malloc(sizeof(node_t));
    if (ndPtr != NULL)
    {
        ndPtr->index = 0;
        ndPtr->next = NULL;
        ndPtr->obj = NULL;
        ndPtr->prev = NULL;
    }
    return ndPtr;
}

static node_t* smmList(int list_nr, int index)
{
    node_t* ndPtr = list_database[list_nr];
    if (listPtr[list_nr] != NULL && listPtr[list_nr]->index <= index)
    {
        ndPtr = listPtr[list_nr];
    }

    if (index < -1)
    {
        printf("[ERROR] smmList() : either list is null or index is wrong! (offset : %i)\n", index);
        return NULL;
    }
    if (index >= list_cnt[list_nr])
    {
        printf("[ERROR] smmList() : index is larger than length (len:%i, index:%i)\n", list_cnt[list_nr], index);
        return NULL;
    }

    while (ndPtr != NULL)
    {
        if (ndPtr->index == index)
            break;
        ndPtr = ndPtr->next;
    }

    return ndPtr;
}

static int updateIndex(int list_nr)
{
    int index = 0;
    node_t* ndPtr = list_database[list_nr];

    while (ndPtr != NULL)
    {
        ndPtr->index = index++;
        ndPtr = ndPtr->next;
    }

    return index;
}

int smmdb_addTail(int list_nr, void* obj)
{
    node_t* ndPtr;
    node_t* newNdPtr;

    if (obj == NULL)
    {
        printf("[ERROR] smmdb_addTail() : Failed to do addTail : input object indicates NULL!\n");
        return -1;
    }

    newNdPtr = genNode();
    if (newNdPtr == NULL)
    {
        printf("[ERROR] smmdb_addTail() : Failed to do addTail : Failed to create a node\n");
        return -1;
    }
    newNdPtr->obj = obj;

    if (list_database[list_nr] == NULL)
    {
        list_database[list_nr] = newNdPtr;
        newNdPtr->index = 0;
    }
    else
    {
        ndPtr = smmList(list_nr, list_cnt[list_nr] - 1);
        ndPtr->next = newNdPtr;
        newNdPtr->prev = ndPtr;
        newNdPtr->index = ndPtr->index + 1;
    }

    listPtr[list_nr] = newNdPtr;
    list_cnt[list_nr]++;

    return 0;
}

int smmdb_deleteData(int list_nr, int index)
{
    node_t* ndPrevPtr;
    node_t* ndNextPtr;
    node_t* delNdPtr;

    if ((delNdPtr = smmList(list_nr, index)) == NULL)
    {
        printf("[ERROR] smmdb_deleteData() : Failed to do deleteData : input index is invalid (%i)!\n", index);
        return -1;
    }

    ndPrevPtr = delNdPtr->prev;
    ndNextPtr = delNdPtr->next;

    if (ndPrevPtr != NULL)
    {
        ndPrevPtr->next = ndNextPtr;
    }
    else
    {
        // 0번(헤드) 노드 삭제 시 리스트의 시작점을 다음 노드로 갱신
        list_database[list_nr] = ndNextPtr;
    }

    if (ndNextPtr != NULL)
    {
        ndNextPtr->prev = ndPrevPtr;
    }

    if (listPtr[list_nr] == delNdPtr)
    {
        listPtr[list_nr] = NULL;
    }

    free(delNdPtr->obj);
    free(delNdPtr);

    list_cnt[list_nr]--;

    if (list_cnt[list_nr] == 0)
    {
        list_database[list_nr] = NULL;
        listPtr[list_nr] = NULL;
    }
    else
    {
        updateIndex(list_nr);
    }

    return 0;
}

int smmdb_len(int list_nr)
{
    return list_cnt[list_nr];
}

void* smmdb_getData(int list_nr, int index)
{
    void* obj = NULL;
    node_t* ndPtr;

    if ((ndPtr = smmList(list_nr, index)) != NULL)
    {
        obj = (void*)ndPtr->obj;
        listPtr[list_nr] = ndPtr;
    }

    if (obj == NULL)
        printf("[ERROR] smmdb_getData() : there is no data of index %i\n", index);

    return obj;
}