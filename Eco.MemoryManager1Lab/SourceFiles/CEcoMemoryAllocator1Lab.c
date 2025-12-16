/*
 * <кодировка символов>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </кодировка символов>
 *
 * <сводка>
 *   IEcoMemoryAllocator1
 * </сводка>
 *
 * <описание>
 *   Данный исходный код описывает реализацию интерфейсов IEcoMemoryAllocator1
 * </описание>
 *
 * <автор>
 *   Copyright (c) 2016 Vladimir Bashev. All rights reserved.
 * </автор>
 *
 */

#include "IEcoSystem1.h"
#include "CEcoMemoryManager1Lab.h"

uint32_t ECOCALLMETHOD
CEcoMemoryAllocator1Lab_623E1838_RetrieveSize(
    IEcoMemoryAllocator1Ptr_t me,
    voidptr_t pv
);



/*
 *
 * <сводка>
 *   Функция QueryInterface
 * </сводка>
 *
 * <описание>
 *   Функция QueryInterface для интерфейса IEcoMemoryAllocator1
 * </описание>
 *
 */
int16_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_QueryInterface(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));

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
 *   Функция AddRef для интерфейса IEcoMemoryAllocator1
 * </описание>
 *
 */
uint32_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_AddRef(/* in */ IEcoMemoryAllocator1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));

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
 *   Функция Release для интерфейса IEcoMemoryAllocator1
 * </описание>
 *
 */
uint32_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Release(/* in */ IEcoMemoryAllocator1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));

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
 *   Функция Alloc
 * </сводка>
 *
 * <описание>
 *   Функция выделения памяти с использованием алгоритма Best Fit
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Alloc(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ uint32_t size) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));

    /* Убрал extern, функция объявлена в заголовке */
    return best_fit_alloc(pCMe, size);
}

/*
 *
 * <сводка>
 *   Функция Free
 * </сводка>
 *
 * <описание>
 *   Функция освобождения памяти с использованием алгоритма Best Fit
 * </описание>
 *
 */
void ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Free(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ voidptr_t pv) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));
    
    /* Убрал extern, функция объявлена в заголовке */
    best_fit_free(pCMe, pv);
}

/*
 *
 * <сводка>
 *   Функция Realloc
 * </сводка>
 *
 * <описание>
 *   Функция перевыделения памяти
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Realloc(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ voidptr_t pv, /* in */ uint32_t size) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));
    void* new_ptr;
    uint32_t old_size;
    uint32_t copy_size;
    char_t* src;
    char_t* dst;
    uint32_t i;

    /* Если указатель нулевой, просто выделяем новую память */
    if (pv == 0) {
        return best_fit_alloc(pCMe, size);
    }

    /* Если размер нулевой, освобождаем память */
    if (size == 0) {
        best_fit_free(pCMe, pv);
        return 0;
    }

    /* Получаем размер старого блока */
    old_size = CEcoMemoryAllocator1Lab_623E1838_RetrieveSize(me, pv);
    
    /* Если новый размер меньше или равен старому, возвращаем тот же указатель */
    if (size <= old_size) {
        return pv;
    }

    /* Выделяем новый блок */
    new_ptr = best_fit_alloc(pCMe, size);
    
    if (new_ptr == 0) {
        return 0;
    }

    /* Копируем данные из старого блока в новый */
    copy_size = (old_size < size) ? old_size : size;
    src = (char_t*)pv;
    dst = (char_t*)new_ptr;
    
    for (i = 0; i < copy_size; i++) {
        dst[i] = src[i];
    }

    /* Освобождаем старый блок */
    best_fit_free(pCMe, pv);

    return new_ptr;
}

/*
 *
 * <сводка>
 *   Функция Copy
 * </сводка>
 *
 * <описание>
 *   Функция копирования памяти
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Copy(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ voidptr_t pvDst, /* in */ voidptr_t pvSrc, /* in */ uint32_t size) {
    uint32_t i;
    char_t* dst = (char_t*)pvDst;
    char_t* src = (char_t*)pvSrc;

    /* Проверка указателей */
    if (pvDst == 0 || pvSrc == 0 || size == 0) {
        return pvDst;
    }

    /* Простое побайтовое копирование */
    for (i = 0; i < size; i++) {
        dst[i] = src[i];
    }

    return pvDst;
}

/*
 *
 * <сводка>
 *   Функция Fill
 * </сводка>
 *
 * <описание>
 *   Функция заполнения памяти заданным значением
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Fill(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ voidptr_t pvDst, /* in */ char_t Fill, /* in */ uint32_t size) {
    uint32_t i;
    char_t* dst = (char_t*)pvDst;

    /* Проверка указателя */
    if (pvDst == 0 || size == 0) {
        return pvDst;
    }

    /* Заполнение памяти заданным байтом */
    for (i = 0; i < size; i++) {
        dst[i] = Fill;
    }

    return pvDst;
}

/*
 *
 * <сводка>
 *   Функция Compare
 * </сводка>
 *
 * <описание>
 *   Функция сравнения двух блоков памяти
 * </описание>
 *
 */
int16_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Compare(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ voidptr_t pv1, /* in */ voidptr_t pv2, /* in */ uint32_t size) {
    uint32_t i;
    char_t* p1 = (char_t*)pv1;
    char_t* p2 = (char_t*)pv2;

    /* Проверка указателей */
    if (pv1 == 0 || pv2 == 0 || size == 0) {
        return 0;
    }

    /* Побайтовое сравнение */
    for (i = 0; i < size; i++) {
        if (p1[i] != p2[i]) {
            return (p1[i] < p2[i]) ? -1 : 1;
        }
    }

    /* Блоки идентичны */
    return 0;
}

/*
 *
 * <сводка>
 *   Функция RetrieveSize
 * </сводка>
 *
 * <описание>
 *   Функция получения размера выделенного блока
 * </описание>
 *
 */
uint32_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_RetrieveSize(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ voidptr_t pv) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));
    
    /* Определение структуры блока для получения размера */
    typedef struct MemoryBlock {
        uint32_t size;
        uint32_t is_free;
        struct MemoryBlock* next;
        struct MemoryBlock* prev;
    } MemoryBlock;
    
    MemoryBlock* block;
    
    if (pv == 0) {
        return 0;
    }
    
    /* Получаем указатель на заголовок блока */
    block = (MemoryBlock*)((char_t*)pv - sizeof(MemoryBlock));
    
    /* Проверяем валидность */
    if ((char_t*)block < pCMe->m_pHeapStart || (char_t*)block >= pCMe->m_pHeapEnd) {
        return 0;
    }
    
    /* Возвращаем размер пользовательских данных (без заголовка и footer) */
    return block->size - sizeof(MemoryBlock) - sizeof(uint32_t);
}
