/*
 * <кодировка символов>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </кодировка символов>
 *
 * <сводка>
 *   EcoVFB1
 * </сводка>
 *
 * <описание>
 *   Данный исходный файл является точкой входа
 * </описание>
 *
 * <автор>
 *   Copyright (c) 2018 Vladimir Bashev. All rights reserved.
 * </автор>
 *
 */


/* Eco OS */
#include "IEcoSystem1.h"
#include "IdEcoMemoryManager1.h"
#include "IdEcoMemoryManager1Lab.h"
#include "IEcoVirtualMemory1.h"
#include "IdEcoTimer1.h"
#include "IEcoSystemTimer1.h"
#include "IdEcoInterfaceBus1.h"
#include "IdEcoFileSystemManagement1.h"
#include "IEcoInterfaceBus1MemExt.h"
#include "IdEcoIPCCMailbox1.h"
#include "IdEcoVFB1.h"
#include "IEcoInterfaceBus1MemExt.h"
#include "IEcoVBIOS1Video.h"
#include "IEcoInterfaceBus1.h"
#include "IEcoMemoryManager1.h"
#include "IEcoMemoryAllocator1.h"

/* Начало свободного участка памяти */
extern char_t __heap_start__;

/* Указатель на интерфейсы */
IEcoVFB1* g_pIVFB = 0;
IEcoVBIOS1Video* g_pIVideo = 0;

/* перевод unsigned (32-bit) в строку (десятичную) */
static uint32_t u32_to_str(uint32_t value, char_t* buf) {
    /* временный буфер для цифр в обратном порядке */
    char_t tmp[12];
    uint32_t i = 0;
    uint32_t j = 0;

    if (value == 0) {
        buf[0] = '0';
        return 1;
    }

    while (value != 0) {
        tmp[i++] = (char_t)('0' + (value % 10));
        value /= 10;
    }

    /* записываем в buf в правильном порядке */
    while (i > 0) {
        i--;
        buf[j++] = tmp[i];
    }

    return j;
}

/* перевод указателя (void*) в hex-строку "0x...".
   Возвращает длину результата. */
static uint32_t ptr_to_hex(void* ptr, char_t* buf) {
    /* На Win32 указатель помещается в unsigned long. */
    unsigned long v = (unsigned long)ptr;
    const char hex[] = "0123456789ABCDEF";
    char_t tmp[16];
    uint32_t ni = 0;
    uint32_t j = 0;

    /* префикс 0x */
    buf[0] = '0';
    buf[1] = 'x';
    j = 2;

    if (v == 0) {
        buf[j++] = '0';
        return j;
    }

    while (v != 0 && ni < (uint32_t)sizeof(tmp)) {
        unsigned int nibble = (unsigned int)(v & 0xF);
        tmp[ni++] = hex[nibble];
        v >>= 4;
    }

    /* tmp содержит hex в обратном порядке */
    while (ni > 0) {
        ni--;
        buf[j++] = tmp[ni];
    }

    return j;
}

/* ---------- Утилиты конкатенации ---------- */
/* Добавляет строку src в dst, начиная с позиции pos. Возвращает количество
   добавленных символов. */
static uint32_t concat_at(char_t* dst, uint32_t dst_max, uint32_t pos, const char_t* src) {
    uint32_t added = 0;
    if (dst == 0 || src == 0 || pos >= dst_max) return 0;
    char_t* d = &dst[pos];
    while (*src != 0 && pos < dst_max) {
        *d++ = *src++;
        pos++;
        added++;
    }
    return added;
}

/* Конкатенирует десятичное представление числа (u32) в dst, начиная с pos. */
static uint32_t concat_u32_at(char_t* dst, uint32_t dst_max, uint32_t pos, uint32_t value) {
    char_t numbuf[16];
    uint32_t nlen = u32_to_str(value, numbuf);
    uint32_t i = 0;
    if (pos >= dst_max) return 0;
    while (i < nlen && pos < dst_max) {
        dst[pos++] = numbuf[i++];
    }
    return nlen <= (dst_max - pos + nlen) ? nlen : i; /* возвращаем записанное */
}

/* Конкатенирует hex-представление указателя в dst, начиная с pos. */
static uint32_t concat_ptr_at(char_t* dst, uint32_t dst_max, uint32_t pos, void* ptr) {
    char_t hexbuf[32];
    uint32_t hlen = ptr_to_hex(ptr, hexbuf);
    uint32_t i = 0;
    if (pos >= dst_max) return 0;
    while (i < hlen && pos < dst_max) {
        dst[pos++] = hexbuf[i++];
    }
    return hlen <= (dst_max - pos + hlen) ? hlen : i;
}

/* ---------- Тест ---------- */
void run_memory_tests_and_show_nostd(IEcoMemoryAllocator1* pIMem, IEcoVBIOS1Video* pIVideo, uint32_t colorConst) {
    void* a = 0;
    void* b = 0;
    void* c = 0;
    void* d = 0;
    void* e = 0;
    void* f = 0;
    void* g = 0;
    void* h = 0; 
    void* i = 0; 
    void* j = 0;

    char_t linebuf[256];
    uint32_t written = 0;

    uint32_t sizeA = 0;
    uint32_t sizeB = 0;
    uint32_t sizeC = 0;
    uint32_t sizeD = 0;
    uint32_t sizeF = 0; /* размер выделенного блока f */

    /* Аллокации: 200, 300, 100, 500, 150 */
    a = (voidptr_t)pIMem->pVTbl->Alloc(pIMem, 200);
    b = (voidptr_t)pIMem->pVTbl->Alloc(pIMem, 300);
    c = (voidptr_t)pIMem->pVTbl->Alloc(pIMem, 100);
    d = (voidptr_t)pIMem->pVTbl->Alloc(pIMem, 500);
    e = (voidptr_t)pIMem->pVTbl->Alloc(pIMem, 150);

    /* Вычисляем размеры вычитанием адресов */
    {
        unsigned long pa = (unsigned long)a;
        unsigned long pb = (unsigned long)b;
        unsigned long pc = (unsigned long)c;
        unsigned long pd = (unsigned long)d;
        unsigned long pe = (unsigned long)e;

        if (pb > pa) sizeA = (uint32_t)(pb - pa); else sizeA = 0;
        if (pc > pb) sizeB = (uint32_t)(pc - pb); else sizeB = 0;
        if (pd > pc) sizeC = (uint32_t)(pd - pc); else sizeC = 0;
        if (pe > pd) sizeD = (uint32_t)(pe - pd); else sizeD = 0;
    }

    /* TEST 1: basic allocation (line 0) */
    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "TEST 1: basic allocation");
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
    written += concat_ptr_at(linebuf, (uint32_t)sizeof(linebuf), written, (void*)0);
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 0, colorConst, linebuf, written);

    /* a = (line 1) -> адрес + вычисленный размер */
    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "a =");
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
    written += concat_ptr_at(linebuf, (uint32_t)sizeof(linebuf), written, a);
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " (");
    written += concat_u32_at(linebuf, (uint32_t)sizeof(linebuf), written, sizeA);
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " bytes)");
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 1, colorConst, linebuf, written);

    /* b = (line 2) */
    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "b =");
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
    written += concat_ptr_at(linebuf, (uint32_t)sizeof(linebuf), written, b);
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " (");
    written += concat_u32_at(linebuf, (uint32_t)sizeof(linebuf), written, sizeB);
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " bytes)");
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 2, colorConst, linebuf, written);

    /* c = (line 3) */
    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "c =");
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
    written += concat_ptr_at(linebuf, (uint32_t)sizeof(linebuf), written, c);
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " (");
    written += concat_u32_at(linebuf, (uint32_t)sizeof(linebuf), written, sizeC);
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " bytes)");
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 3, colorConst, linebuf, written);

    /* d = (line 4) */
    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "d =");
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
    written += concat_ptr_at(linebuf, (uint32_t)sizeof(linebuf), written, d);
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " (");
    written += concat_u32_at(linebuf, (uint32_t)sizeof(linebuf), written, sizeD);
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " bytes)");
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 4, colorConst, linebuf, written);

    /* e = (line 5) -> адрес + пометка unknown (неизвестен справа) */
    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "e =");
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
    written += concat_ptr_at(linebuf, (uint32_t)sizeof(linebuf), written, e);
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " (");
    written += concat_u32_at(linebuf, (uint32_t)sizeof(linebuf), written, 192);
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " bytes)");
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 5, colorConst, linebuf, written);

    /* Освобождаем центральный (3-й) блок (c) */
    pIMem->pVTbl->Free(pIMem, c);

    /* -------------------- TEST 2 -------------------- */
    f = (voidptr_t)pIMem->pVTbl->Alloc(pIMem, 140);

    /* Попробуем вычислить размер f вычитанием ближайшего большего адреса */
    {
        unsigned long pa = (unsigned long)a;
        unsigned long pb = (unsigned long)b;
        unsigned long pc = (unsigned long)c; 
        unsigned long pd = (unsigned long)d;
        unsigned long pe = (unsigned long)e;
        unsigned long pf = (unsigned long)f;

        unsigned long next_addr = 0;

        /* Проверяем каждый кандидат по очереди, поддерживая минимальный адрес > pf */
        if (pa > pf) {
            next_addr = pa;
        }
        if (pb > pf) {
            if (next_addr == 0 || pb < next_addr) next_addr = pb;
        }
        if (pc > pf) {
            if (next_addr == 0 || pc < next_addr) next_addr = pc;
        }
        if (pd > pf) {
            if (next_addr == 0 || pd < next_addr) next_addr = pd;
        }
        if (pe > pf) {
            if (next_addr == 0 || pe < next_addr) next_addr = pe;
        }

        if (next_addr != 0) {
            sizeF = (uint32_t)(next_addr - pf);
        } else {
            sizeF = 0; /* unknown */
        }

        written = 0;
        written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "TEST 2: alloc 140 (expect > e)");
        pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 7, colorConst, linebuf, written);

        written = 0;
        written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "f =");
        written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
        written += concat_ptr_at(linebuf, (uint32_t)sizeof(linebuf), written, f);
        if (sizeF != 0) {
            written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " (");
            written += concat_u32_at(linebuf, (uint32_t)sizeof(linebuf), written, sizeF);
            written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " bytes)");
        } else {
            written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
        }
        pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 8, colorConst, linebuf, written);

        /* Результат проверки: если адрес f > адрес e -> OK, иначе FAIL */
        written = 0;
        if ((unsigned long)f > (unsigned long)e) {
            written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "MATCH: OK (f > e)");
        } else {
            written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "MATCH: FAIL (f <= e)");
        }
        pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 9, colorConst, linebuf, written);
    }

    pIMem->pVTbl->Free(pIMem, a);

    /* -------------------- TEST 3 -------------------- */
    g = (voidptr_t)pIMem->pVTbl->Alloc(pIMem, 140);

    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "TEST 3: alloc 140 (expect == a)");
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 11, colorConst, linebuf, written);

    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "g =");
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
    written += concat_ptr_at(linebuf, (uint32_t)sizeof(linebuf), written, g);
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 12, colorConst, linebuf, written);

    written = 0;
    if (g == a) {
        written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "MATCH: OK (g == a)");
    } else {
        written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "MATCH: FAIL (g != a)");
    }
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 13, colorConst, linebuf, written);

    /* В конце TEST 3 освобождаем g и e */
    if (g) { pIMem->pVTbl->Free(pIMem, g); }
    if (e) { pIMem->pVTbl->Free(pIMem, e); }

    /* -------------------- TEST 4 -------------------- */
    h = (voidptr_t)pIMem->pVTbl->Alloc(pIMem, 149);

    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "TEST 4: alloc 149 (expect == e)");
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 15, colorConst, linebuf, written);

    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "h =");
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
    written += concat_ptr_at(linebuf, (uint32_t)sizeof(linebuf), written, h);
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 16, colorConst, linebuf, written);

    written = 0;
    if (h == e) {
        written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "MATCH: OK (h == e)");
    } else {
        written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "MATCH: FAIL (h != e)");
    }
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 17, colorConst, linebuf, written);

    if (h) { pIMem->pVTbl->Free(pIMem, h); }
    if (f) { pIMem->pVTbl->Free(pIMem, f); }

    /* -------------------- TEST 5 -------------------- */
    i = (voidptr_t)pIMem->pVTbl->Alloc(pIMem, 65);

    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "TEST 5: alloc 65 (expect == c)");
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 19, colorConst, linebuf, written);

    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "i =");
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
    written += concat_ptr_at(linebuf, (uint32_t)sizeof(linebuf), written, i);
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 20, colorConst, linebuf, written);

    written = 0;
    if (i == c) {
        written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "MATCH: OK (i == c)");
    } else {
        written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "MATCH: FAIL (i != c)");
    }
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 21, colorConst, linebuf, written);

    if (i) { pIMem->pVTbl->Free(pIMem, i); }
    if (b) { pIMem->pVTbl->Free(pIMem, b); }
    if (d) { pIMem->pVTbl->Free(pIMem, d); }

    /* -------------------- TEST 6 -------------------- */
    j = (voidptr_t)pIMem->pVTbl->Alloc(pIMem, 1500);

    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "TEST 6: alloc 1500 (expect == a)");
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 23, colorConst, linebuf, written);

    written = 0;
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "j =");
    written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, " ");
    written += concat_ptr_at(linebuf, (uint32_t)sizeof(linebuf), written, j);
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 24, colorConst, linebuf, written);

    written = 0;
    if (j == a) {
        written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "MATCH: OK (j == a)");
    } else {
        written += concat_at(linebuf, (uint32_t)sizeof(linebuf), written, "MATCH: FAIL (j != a)");
    }
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, 25, colorConst, linebuf, written);

    if (j) { pIMem->pVTbl->Free(pIMem, j);}
}


/*
 *
 * <сводка>
 *   Функция EcoMain
 * </сводка>
 *
 * <описание>
 *   Функция EcoMain - точка входа
 * </описание>
 *
 */
int16_t EcoMain(IEcoUnknown* pIUnk) {
    int16_t result = -1;
    /* Указатель на системный интерфейс */
    IEcoSystem1* pISys = 0;
    /* Указатель на интерфейс работы с системной интерфейсной шиной */
    IEcoInterfaceBus1* pIBus = 0;
    /* Указатель на интерфейс работы с памятью */
    IEcoMemoryAllocator1* pIMem = 0;
    IEcoMemoryManager1* pIMemMgr = 0;
    IEcoInterfaceBus1MemExt* pIMemExt = 0;
    IEcoVirtualMemory1* pIVrtMem = 0;
    /* Указатель на интерфейс для работы c буфером кадров видеоустройства */
    IEcoVFB1* pIVFB = 0;
    ECO_VFB_1_SCREEN_MODE xScreenMode = {0};
    IEcoVBIOS1Video* pIVideo = 0;

    /* Создание экземпляра интерфейсной шины */
    result = GetIEcoComponentFactoryPtr_00000000000000000000000042757331->pVTbl->Alloc(GetIEcoComponentFactoryPtr_00000000000000000000000042757331, 0, 0, &IID_IEcoInterfaceBus1, (void **)&pIBus);
    /* Проверка */
    if (result != 0 && pIBus == 0) {
        /* Освобождение в случае ошибки */
        goto Release;
    }

    /* Регистрация статического компонента для работы с памятью */
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoMemoryManager1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_0000000000000000000000004D656D31);
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoMemoryManager1Lab, (IEcoUnknown*)GetIEcoComponentFactoryPtr_81589BFED0B84B1194524BEE623E1838);
    /* Проверка */
    if (result != 0) {
        /* Освобождение в случае ошибки */
        goto Release;
    }

    /* Регистрация статического компонента для работы с ящиком прошивки */
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoIPCCMailbox1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_F10BC39A4F2143CF8A1E104650A2C302);
    /* Проверка */
    if (result != 0) {
        /* Освобождение в случае ошибки */
        goto Release;
    }

    /* Регистрация статического компонента для работы с VBF */
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoVFB1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_939B1DCDB6404F7D9C072291AF252188);
    /* Проверка */
    if (result != 0) {
        /* Освобождение в случае ошибки */
        goto Release;
    }

    /* Получение интерфейса для работы с видео сервисами VBF */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoVFB1, 0, &IID_IEcoVFB1, (void**) &pIVFB);
    /* Проверка */
    if (result != 0 || pIVFB == 0) {
        /* Освобождение в случае ошибки */
        goto Release;
    }

    /* Получение информации о текущем режиме экрана */
    result = pIVFB->pVTbl->get_Mode(pIVFB, &xScreenMode);
    pIVFB->pVTbl->Create(pIVFB, 0, 0, xScreenMode.Width, xScreenMode.Height);
    result = pIVFB->pVTbl->QueryInterface(pIVFB, &IID_IEcoVBIOS1Video, (void**) &pIVideo);

    /* Запрос расширения интерфейсной шины */
    result = pIBus->pVTbl->QueryInterface(pIBus, &IID_IEcoInterfaceBus1MemExt, (void**)&pIMemExt);
    if (result == 0 && pIMemExt != 0) {
        /* Устанавливаем наш менеджер памяти с Best Fit */
        pIMemExt->pVTbl->set_Manager(pIMemExt, &CID_EcoMemoryManager1Lab);
        /* Установка разрешения расширения пула */
        pIMemExt->pVTbl->set_ExpandPool(pIMemExt, 1);
    }


    /* Получение интерфейса управления памятью Best Fit */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1Lab, 0, &IID_IEcoMemoryManager1, (void**) &pIMemMgr);
    if (result != 0 || pIMemMgr == 0) {
        /* Возврат в случае ошибки */
        return result;
    }


    /* Выделение области памяти 512 КБ */
    result = pIMemMgr->pVTbl->Init(pIMemMgr, &__heap_start__, 0x080000);


    /* Получение интерфейса аллокатора для тестов */
    result = pIMemMgr->pVTbl->QueryInterface(pIMemMgr, &IID_IEcoMemoryAllocator1, (void**)&pIMem);

    /* Получение интерфейса для работы с виртуальной памятью */
    result = pIMemMgr->pVTbl->QueryInterface(pIMemMgr, &IID_IEcoVirtualMemory1, (void**)&pIVrtMem);
    if (result == 0 && pIVrtMem != 0) {
        /* Инициализация виртуальной памяти */
        //result = pIVrtMem->pVTbl->Init(pIVrtMem);
        /* TO DO */
    }

    
    g_pIVideo = pIVideo;
	g_pIVFB = pIVFB;

    run_memory_tests_and_show_nostd(pIMem, g_pIVideo, CHARACTER_ATTRIBUTE_FORE_COLOR_WHITTE);

    while(1) {
        asm volatile ("NOP\n\t" ::: "memory");
    }

Release:

    /* Освобождение интерфейса для работы с интерфейсной шиной */
    if (pIBus != 0) {
        pIBus->pVTbl->Release(pIBus);
    }

    /* Освобождение интерфейса работы с памятью */
    if (pIMem != 0) {
        pIMem->pVTbl->Release(pIMem);
    }

    /* Освобождение интерфейса VFB */
    if (pIVFB != 0) {
        pIVFB->pVTbl->Release(pIVFB);
    }

    /* Освобождение системного интерфейса */
    if (pISys != 0) {
        pISys->pVTbl->Release(pISys);
    }

    return result;
}
