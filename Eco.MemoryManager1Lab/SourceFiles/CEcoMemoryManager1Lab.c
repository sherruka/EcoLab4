/*
 * <кодировка символов>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </кодировка символов>
 *
 * <сводка>
 *   CEcoMemoryManager1Lab_623E1838
 * </сводка>
 *
 * <описание>
 *   Данный исходный код описывает реализацию интерфейсов CEcoMemoryManager1Lab_623E1838
 *   с алгоритмом Best Fit для выделения памяти
 * </описание>
 *
 * <автор>
 *   Copyright (c) 2018 Vladimir Bashev. All rights reserved.
 * </автор>
 *
 */

#include "IEcoSystem1.h"
#include "IEcoInterfaceBus1.h"
#include "IdEcoInterfaceBus1.h"
#include "IEcoInterfaceBus1MemExt.h"
#include "CEcoMemoryManager1Lab.h"
#include "CEcoMemoryAllocator1Lab.h"
#include "CEcoVirtualMemory1Lab.h"

/* Определение структуры блока памяти с Boundary Tags */
typedef struct MemoryBlock {
    uint32_t size;              /* Размер блока (включая заголовок и footer) */
    uint32_t is_free;           /* 1 - свободен, 0 - занят */
    struct MemoryBlock* next;   /* Указатель на следующий блок */
    struct MemoryBlock* prev;   /* Указатель на предыдущий блок */
} MemoryBlock;

/* Размер заголовка блока */
#define BLOCK_HEADER_SIZE sizeof(MemoryBlock)
#define BLOCK_FOOTER_SIZE sizeof(uint32_t)
#define MIN_BLOCK_SIZE (BLOCK_HEADER_SIZE + BLOCK_FOOTER_SIZE + 16)

/* Макросы для работы с footer */
#define GET_FOOTER(block) ((uint32_t*)((char_t*)(block) + (block)->size - BLOCK_FOOTER_SIZE))
#define SET_FOOTER(block) (*GET_FOOTER(block) = (block)->size)

/* Макросы для получения предыдущего и следующего блока по адресу */
#define NEXT_BLOCK(block) ((MemoryBlock*)((char_t*)(block) + (block)->size))
#define PREV_BLOCK(block) ((MemoryBlock*)((char_t*)(block) - (*(uint32_t*)((char_t*)(block) - BLOCK_FOOTER_SIZE))))

/* Выравнивание по 16 байт для ARM64 */
#define ALIGN_SIZE(size) (((size) + 15) & ~15)

/* --- Forward declarations of VTables --- */
extern IEcoMemoryManager1VTbl g_x00000000000000000000B00000000101VTbl_623E1838;
extern IEcoMemoryAllocator1VTbl g_x00000000000000000000B00000000102VTbl_623E1838;
extern IEcoVirtualMemory1VTbl  g_x00000000000000000000B00000000103VTbl_623E1838;


/* Выделяем память под один экземпляр */
CEcoMemoryManager1Lab_623E1838 g_xCEcoMemoryManager1Lab_623E1838 = {
    &g_x00000000000000000000B00000000101VTbl_623E1838,  /* m_pVTblIMgr */
    &g_x00000000000000000000B00000000102VTbl_623E1838,  /* m_pVTblIMem */
    &g_x00000000000000000000B00000000103VTbl_623E1838,  /* m_pVTblIVirtual */
    0,  /* m_cRef */
    0,  /* DataAbortHandler */
    0,  /* m_pIBusMem */
    0,  /* m_pISys */
    0,  /* m_pIMemMgr */
    0,  /* m_pIMem */
#ifdef ECO_BCM283X
    0,  /* m_pIProperty */
#endif
    0,  /* m_iBlockNum */
    0,  /* m_iHeapSize */
    0,  /* m_iAllocSize */
    0,  /* m_pHeapStart */
    0,  /* m_pHeapBreak */
    0,  /* m_pHeapEnd */
    0   /* m_mutex */
};

/*
 *
 * <сводка>
 *   Функция QueryInterface
 * </сводка>
 *
 * <описание>
 *   Функция QueryInterface для интерфейса IEcoMemoryManager1Lab
 * </описание>
 *
 */
static int16_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_QueryInterface(/* in */ IEcoMemoryManager1Ptr_t me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;

    /* Проверка указателей */
    if (me == 0 || ppv == 0) {
        return ERR_ECO_POINTER;
    }

    /* Проверка и получение запрошенного интерфейса */
    if ( IsEqualUGUID(riid, &IID_IEcoMemoryManager1) ) {
        *ppv = &pCMe->m_pVTblIMgr;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else if ( IsEqualUGUID(riid, &IID_IEcoMemoryAllocator1) ) {
        *ppv = &pCMe->m_pVTblIMem;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else if ( IsEqualUGUID(riid, &IID_IEcoVirtualMemory1) ) {
        *ppv = &pCMe->m_pVTblIVirtual;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else if ( IsEqualUGUID(riid, &IID_IEcoUnknown) ) {
        *ppv = &pCMe->m_pVTblIMgr;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else {
        *ppv = 0;
        return ERR_ECO_NOINTERFACE;
    }
    return ERR_ECO_SUCCESES;
}

/*
 *
 * <сводка>
 *   Функция AddRef
 * </сводка>
 *
 * <описание>
 *   Функция AddRef для интерфейса IEcoMemoryManager1Lab
 * </описание>
 *
 */
static uint32_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_AddRef(/* in */ IEcoMemoryManager1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;

    /* Проверка указателя */
    if (me == 0 ) {
        return -1;
    }

    return atomicincrement_int32_t(&pCMe->m_cRef);
}

/*
 *
 * <сводка>
 *   Функция Release
 * </сводка>
 *
 * <описание>
 *   Функция Release для интерфейса IEcoMemoryManager1Lab
 * </описание>
 *
 */
static uint32_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_Release(/* in */ IEcoMemoryManager1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;

    /* Проверка указателя */
    if (me == 0 ) {
        return -1;
    }

    /* Уменьшение счетчика ссылок на компонент */
    atomicdecrement_int32_t(&pCMe->m_cRef);

    /* В случае обнуления счетчика, освобождение данных экземпляра */
    if ( pCMe->m_cRef == 0 ) {
        deleteCEcoMemoryManager1Lab_623E1838((IEcoMemoryManager1*)pCMe);
        return 0;
    }
    return pCMe->m_cRef;
}

/*
 *
 * <сводка>
 *   Функция Init
 * </сводка>
 *
 * <описание>
 *   Функция инициализации менеджера памяти с алгоритмом Best Fit
 * </описание>
 *
 */
static int16_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_Init(/* in */ IEcoMemoryManager1Ptr_t me, /* in */ voidptr_t startAddress, /* in */ uint32_t size) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;
    MemoryBlock* initial_block;

    /* Проверка указателей */
    if (me == 0 || startAddress == 0 || size < MIN_BLOCK_SIZE) {
        return -1;
    }

    /* Инициализация менеджера памяти Best Fit */
    pCMe->m_pHeapStart = (char_t*)startAddress;
    pCMe->m_pHeapEnd = (char_t*)startAddress + size;
    pCMe->m_iHeapSize = size;
    pCMe->m_iAllocSize = 0;
    pCMe->m_iBlockNum = 0;
    pCMe->m_pHeapBreak = pCMe->m_pHeapStart;

    /* Создаем начальный свободный блок, занимающий всю память */
    initial_block = (MemoryBlock*)pCMe->m_pHeapStart;
    initial_block->size = size;
    initial_block->is_free = 1;
    initial_block->next = 0;
    initial_block->prev = 0;
    
    /* Устанавливаем footer для начального блока */
    SET_FOOTER(initial_block);

    /* Сохраняем указатель на первый блок в m_pHeapBreak */
    pCMe->m_pHeapBreak = (char_t*)initial_block;

    /* Инициализируем базовый менеджер памяти если он есть */
    if (pCMe->m_pIMemMgr != 0) {
        pCMe->m_pIMemMgr->pVTbl->Init(pCMe->m_pIMemMgr, startAddress, size);
        pCMe->m_pIMemMgr->pVTbl->QueryInterface(pCMe->m_pIMemMgr, &IID_IEcoMemoryAllocator1, (voidptr_t)&pCMe->m_pIMem);
    }

    return 0;
}

/*
 *
 * <сводка>
 *   Функция coalesce_blocks
 * </сводка>
 *
 * <описание>
 *   Функция объединения соседних свободных блоков
 * </описание>
 *
 */
static void coalesce_blocks(CEcoMemoryManager1Lab_623E1838* pCMe, MemoryBlock* block) {
    MemoryBlock* next_block;
    MemoryBlock* prev_block;

    /* Проверяем возможность объединения со следующим блоком */
    if ((char_t*)block + block->size < pCMe->m_pHeapEnd) {
        next_block = NEXT_BLOCK(block);
        if (next_block->is_free) {
            /* Объединяем с следующим блоком */
            block->size += next_block->size;
            block->next = next_block->next;
            if (next_block->next != 0) {
                next_block->next->prev = block;
            }
            SET_FOOTER(block);
        }
    }

    /* Проверяем возможность объединения с предыдущим блоком */
    if ((char_t*)block > pCMe->m_pHeapStart) {
        prev_block = PREV_BLOCK(block);
        if (prev_block->is_free) {
            /* Объединяем с предыдущим блоком */
            prev_block->size += block->size;
            prev_block->next = block->next;
            if (block->next != 0) {
                block->next->prev = prev_block;
            }
            SET_FOOTER(prev_block);
        }
    }
}

/*
 *
 * <сводка>
 *   Функция split_block
 * </сводка>
 *
 * <описание>
 *   Функция разделения блока на два, если остаток достаточно большой
 * </описание>
 *
 */
static void split_block(MemoryBlock* block, uint32_t size) {
    MemoryBlock* new_block;
    uint32_t remaining_size;

    remaining_size = block->size - size;
    
    /* Разделяем только если остаток больше минимального размера */
    if (remaining_size >= MIN_BLOCK_SIZE) {
        /* Создаем новый блок из оставшейся памяти */
        block->size = size;
        SET_FOOTER(block);
        
        new_block = NEXT_BLOCK(block);
        new_block->size = remaining_size;
        new_block->is_free = 1;
        new_block->next = block->next;
        new_block->prev = block;
        
        if (block->next != 0) {
            block->next->prev = new_block;
        }
        block->next = new_block;
        
        SET_FOOTER(new_block);
    }
}

/*
 *
 * <сводка>
 *   Функция best_fit_alloc
 * </сводка>
 *
 * <описание>
 *   Функция выделения памяти по алгоритму Best Fit
 * </описание>
 *
 */
void* best_fit_alloc(CEcoMemoryManager1Lab_623E1838* pCMe, uint32_t size) {
    MemoryBlock* current;
    MemoryBlock* best_block = 0;
    uint32_t best_size = 0xFFFFFFFF;
    uint32_t required_size;
    void* user_ptr;

    /* Выравниваем размер и добавляем место для заголовка и footer */
    required_size = ALIGN_SIZE(size + BLOCK_HEADER_SIZE + BLOCK_FOOTER_SIZE);
    
    /* Гарантируем минимальный размер блока */
    if (required_size < MIN_BLOCK_SIZE) {
        required_size = MIN_BLOCK_SIZE;
    }

    /* Реализация алгоритма Best Fit */
    /* Ищем наименьший подходящий свободный блок */
    current = (MemoryBlock*)pCMe->m_pHeapStart;
    
    while ((char_t*)current < pCMe->m_pHeapEnd && current->size > 0) {
        if (current->is_free && current->size >= required_size) {
            /* Если этот блок меньше текущего лучшего, запоминаем его */
            if (current->size < best_size) {
                best_block = current;
                best_size = current->size;
                
                /* Если нашли блок точно подходящего размера, можно остановиться */
                if (best_size == required_size) {
                    break;
                }
            }
        }
        current = NEXT_BLOCK(current);
    }

    /* Если не нашли подходящий блок */
    if (best_block == 0) {
        return 0;
    }

    /* Разделяем блок, если есть достаточный остаток */
    split_block(best_block, required_size);
    
    /* Помечаем блок как занятый */
    best_block->is_free = 0;
    SET_FOOTER(best_block);

    /* Обновляем статистику */
    pCMe->m_iAllocSize += best_block->size;
    pCMe->m_iBlockNum++;

    /* Возвращаем указатель на пользовательскую память (после заголовка) */
    user_ptr = (void*)((char_t*)best_block + BLOCK_HEADER_SIZE);
    
    return user_ptr;
}

/*
 *
 * <сводка>
 *   Функция best_fit_free
 * </сводка>
 *
 * <описание>
 *   Функция освобождения памяти с объединением соседних блоков
 * </описание>
 *
 */
void best_fit_free(CEcoMemoryManager1Lab_623E1838* pCMe, void* ptr) {
    MemoryBlock* block;

    if (ptr == 0) {
        return;
    }

    /* Получаем указатель на заголовок блока */
    block = (MemoryBlock*)((char_t*)ptr - BLOCK_HEADER_SIZE);
    
    /* Проверяем валидность блока */
    if ((char_t*)block < pCMe->m_pHeapStart || (char_t*)block >= pCMe->m_pHeapEnd) {
        return;
    }

    /* Проверяем, что блок был занят */
    if (block->is_free) {
        return; /* Двойное освобождение */
    }

    /* Обновляем статистику */
    pCMe->m_iAllocSize -= block->size;
    pCMe->m_iBlockNum--;

    /* Помечаем блок как свободный */
    block->is_free = 1;
    SET_FOOTER(block);

    /* Объединяем с соседними свободными блоками */
    coalesce_blocks(pCMe, block);
}

/*
 *
 * <сводка>
 *   Функция get_Status
 * </сводка>
 *
 * <описание>
 *   Функция получения статуса менеджера памяти
 * </описание>
 *
 */
static bool_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_get_Status(/* in */ IEcoMemoryManager1Ptr_t me, /* in | out */ ECOMEMORYMANAGER1STATUS* status) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;

    /* Проверка указателей */
    if (me == 0 || status == 0) {
        return 0;
    }

    status->lowAddr = (uint32_t)((uint64_t)pCMe->m_pHeapStart);
    status->highAddr = (uint32_t)((uint64_t)pCMe->m_pHeapStart >> 32);
    status->totalSize = pCMe->m_iHeapSize;
    status->freeSize = status->totalSize - pCMe->m_iAllocSize;
    status->usedBlocks = pCMe->m_iBlockNum;

    return 1;
}

/*
 *
 * <сводка>
 *   Функция get_UsedBlocks
 * </сводка>
 *
 * <описание>
 *   Функция получения информации о занятых блоках памяти
 * </описание>
 *
 */
static bool_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_get_UsedBlocks(/* in */ IEcoMemoryManager1Ptr_t me, /* in | out */ ECOMEMORYMANAGER1BLOCK* blocks, /* in | out */ uint32_t* sizeInBlocks) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;
    MemoryBlock* current;
    uint32_t block_count = 0;
    uint32_t max_blocks;

    /* Проверка указателей */
    if (me == 0 || blocks == 0 || sizeInBlocks == 0) {
        return 0;
    }

    max_blocks = *sizeInBlocks;
    current = (MemoryBlock*)pCMe->m_pHeapStart;

    /* Проходим по всем блокам и собираем информацию о занятых */
    while ((char_t*)current < pCMe->m_pHeapEnd && current->size > 0 && block_count < max_blocks) {
        if (!current->is_free) {
            blocks[block_count].lowAddr = (uint32_t)((uint64_t)current);
            blocks[block_count].highAddr = (uint32_t)((uint64_t)current >> 32);
            blocks[block_count].size = current->size;
            block_count++;
        }
        current = NEXT_BLOCK(current);
    }

    *sizeInBlocks = block_count;
    return 1;
}

/*
 *
 * <сводка>
 *   Функция Init
 * </сводка>
 *
 * <описание>
 *   Функция инициализации экземпляра
 * </описание>
 *
 */
int16_t ECOCALLMETHOD initCEcoMemoryManager1Lab_623E1838(/*in*/ IEcoMemoryManager1Ptr_t me, /* in */ IEcoUnknownPtr_t pIUnkSystem) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;
    IEcoInterfaceBus1* pIBus = 0;
    int16_t result = -1;

    /* Проверка указателей */
    if (me == 0 ) {
        return -1;
    }

    /* Сохранение указателя на системный интерфейс */
    pCMe->m_pISys = (IEcoSystem1*)pIUnkSystem;
    
    /* Инициализация данных */
    pCMe->m_iBlockNum = 0;
    pCMe->m_iHeapSize = 0;
    pCMe->m_iAllocSize = 0;
    pCMe->m_pHeapStart = 0;
    pCMe->m_pHeapBreak = 0;
    pCMe->m_pHeapEnd = 0;
    pCMe->m_mutex = 0;

    /* Получение интерфейса шины */
    if (pCMe->m_pISys != 0) {
        result = pCMe->m_pISys->pVTbl->QueryInterface(pCMe->m_pISys, &IID_IEcoInterfaceBus1, (voidptr_t)&pIBus);
        if (result == 0 && pIBus != 0) {
            /* Получение базового менеджера памяти */
            result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1, 0, &IID_IEcoMemoryManager1, (void**) &pCMe->m_pIMemMgr);
            pIBus->pVTbl->Release(pIBus);
        }
    }

    return 0;
}

/* Create Virtual Table */
IEcoMemoryManager1VTbl g_x00000000000000000000B00000000101VTbl_623E1838 = {
    CEcoMemoryManager1Lab_623E1838_QueryInterface,
    CEcoMemoryManager1Lab_623E1838_AddRef,
    CEcoMemoryManager1Lab_623E1838_Release,
    CEcoMemoryManager1Lab_623E1838_Init,
    CEcoMemoryManager1Lab_623E1838_get_Status,
    CEcoMemoryManager1Lab_623E1838_get_UsedBlocks
};

/* Create Virtual Table */
IEcoMemoryAllocator1VTbl g_x00000000000000000000B00000000102VTbl_623E1838 = {
    CEcoMemoryAllocator1Lab_623E1838_QueryInterface,
    CEcoMemoryAllocator1Lab_623E1838_AddRef,
    CEcoMemoryAllocator1Lab_623E1838_Release,
    CEcoMemoryAllocator1Lab_623E1838_Alloc,
    CEcoMemoryAllocator1Lab_623E1838_Free,
    CEcoMemoryAllocator1Lab_623E1838_Realloc,
    CEcoMemoryAllocator1Lab_623E1838_Copy,
    CEcoMemoryAllocator1Lab_623E1838_Fill,
    CEcoMemoryAllocator1Lab_623E1838_Compare
};

/* Create Virtual Table */
IEcoVirtualMemory1VTbl g_x00000000000000000000B00000000103VTbl_623E1838 = {
    CEcoVirtualMemory1Lab_623E1838_QueryInterface,
    CEcoVirtualMemory1Lab_623E1838_AddRef,
    CEcoVirtualMemory1Lab_623E1838_Release,
    CEcoVirtualMemory1Lab_623E1838_Init,
    CEcoVirtualMemory1Lab_623E1838_Alloc,
    CEcoVirtualMemory1Lab_623E1838_Free
};

/*
 *
 * <сводка>
 *   Функция Create
 * </сводка>
 *
 * <описание>
 *   Функция создания экземпляра
 * </описание>
 *
 */
int16_t ECOCALLMETHOD createCEcoMemoryManager1Lab_623E1838(/* in */ IEcoUnknownPtr_t pIUnkSystem, /* in */ IEcoUnknownPtr_t pIUnkOuter, /* out */ IEcoMemoryManager1Ptr_t* ppIMemMgr) {
    CEcoMemoryManager1Lab_623E1838* pCMe = 0;
    int16_t result = -1;
    IEcoInterfaceBus1* pIBus = 0;

    /* Проверка указателей */
    if (ppIMemMgr == 0) {
        return result;
    }

    /* Получение указателя на структуру компонента управления памятью расположенной в области инициализированных данных */
    pCMe = &g_xCEcoMemoryManager1Lab_623E1838;

    /* Проверка счетчика ссылок на компонент */
    if (pCMe->m_cRef == 0 ) {
        /* Установка счетчика ссылок на компонент */
        pCMe->m_cRef = 1;

        /* Сохранение указателя на системный интерфейс */
        pCMe->m_pISys = (IEcoSystem1*)pIUnkSystem;

        /* Инициализация данных */
        pCMe->m_iBlockNum = 0;
        pCMe->m_iHeapSize = 0;
        pCMe->m_iAllocSize = 0;
        pCMe->m_pHeapStart = 0;
        pCMe->m_pHeapBreak = 0;
        pCMe->m_pHeapEnd = 0;
        pCMe->m_mutex = 0;

        /* Получение интерфейса управления памятью */
        pCMe->m_pIMemMgr= 0;
        if (pCMe->m_pISys != 0) {
            result = pCMe->m_pISys->pVTbl->QueryInterface(pCMe->m_pISys, &IID_IEcoInterfaceBus1, (voidptr_t)&pIBus);
            if (result == 0 && pIBus != 0) {
                result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1, 0, &IID_IEcoMemoryManager1, (void**) &pCMe->m_pIMemMgr);
                if (result != 0 || pCMe->m_pIMemMgr == 0) {
                    /* Не критично - может работать без базового менеджера */
                    pCMe->m_pIMemMgr = 0;
                }
                /* Получение интерфейса для работы с прошивкой */
#ifdef ECO_BCM283X
                pCMe->m_pIProperty = 0;
                result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoIPCCMailbox1, 0, &IID_IEcoIPCCMailbox1, (voidptr_t*) &pCMe->m_pIProperty);
#endif
                pIBus->pVTbl->Release(pIBus);
            }
        }
        result = 0; // Возвращаем успех даже если не получили базовый менеджер
    }
    else {
        pCMe->m_cRef++;
        result = 0;
    }

    /* Возврат указателя на интерфейс */
    *ppIMemMgr = (IEcoMemoryManager1*)pCMe;

    return result; // Возвращаем корректный result
}

/*
 *
 * <сводка>
 *   Функция Delete
 * </сводка>
 *
 * <описание>
 *   Функция освобождения экземпляра
 * </описание>
 *
 */
void ECOCALLMETHOD deleteCEcoMemoryManager1Lab_623E1838(/* in */ IEcoMemoryManager1* pIMemMgr) {
    /*CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)pIMemMgr;*/
}
