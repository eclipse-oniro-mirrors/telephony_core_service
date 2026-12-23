/*
 * Copyright (C) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
 
#ifndef __STUB_H__
#define __STUB_H__

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <new>

#include <sys/mman.h>
#include <unistd.h>

#if defined(__aarch64__)
constexpr size_t STUB_CODE_SIZE = 16;
constexpr uint32_t ARM64_LDR_X_LITERAL_BASE = 0x58000040U;
constexpr uint32_t ARM64_BR_X_BASE = 0xd61f0120U;
constexpr uint32_t ARM64_SCRATCH_REG_NO = 9U;
constexpr uint32_t ARM64_BR_REG_SHIFT = 5U;
constexpr size_t ARM64_LITERAL_POOL_OFFSET = 8;
#elif defined(__x86_64__)
constexpr size_t STUB_CODE_SIZE = 13;
constexpr unsigned char X86_MOV_R11_OPCODE = 0x49;
constexpr unsigned char X86_MOV_R11_MODRM = 0xbb;
constexpr size_t X86_MOV_R11_MODRM_OFFSET = 1;
constexpr size_t X86_MOV_R11_IMM_OFFSET = 2;
constexpr unsigned char X86_JMP_R11_OPCODE = 0x41;
constexpr unsigned char X86_JMP_R11_MODRM = 0xff;
constexpr unsigned char X86_JMP_R11_MODRM_TAIL = 0xe3;
constexpr size_t X86_JMP_R11_OPCODE_OFFSET = 10;
constexpr size_t X86_JMP_R11_MODRM_OFFSET = 11;
constexpr size_t X86_JMP_R11_TAIL_OFFSET = 12;
#elif defined(__arm__)
constexpr size_t STUB_CODE_SIZE = 12;
constexpr size_t ARM32_STUB_HALFWORD_COUNT = 6;
constexpr uint16_t ARM32_MOVW_R12_BASE = 0xF240U;
constexpr uint16_t ARM32_MOVT_R12_BASE = 0xF2C0U;
constexpr uint16_t ARM32_BX_R12 = 0x4760U;
constexpr uint16_t ARM32_NOP = 0xBF00U;
constexpr uint32_t ARM32_R12_REG_NO = 12U;
constexpr uint32_t ARM32_IMM16_SHIFT = 16U;
constexpr uint32_t ARM32_IMM4_SHIFT = 12U;
constexpr uint32_t ARM32_I_BIT_SHIFT = 11U;
constexpr uint32_t ARM32_IMM3_SHIFT = 8U;
constexpr uint32_t ARM32_HALFWORD_I_SHIFT = 10U;
constexpr uint32_t ARM32_HALFWORD_IMM3_SHIFT = 12U;
constexpr uint32_t ARM32_HALFWORD_RD_SHIFT = 8U;
constexpr uint32_t ARM32_IMM4_MASK = 0x0FU;
constexpr uint32_t ARM32_ONE_BIT_MASK = 0x01U;
constexpr uint32_t ARM32_IMM3_MASK = 0x07U;
constexpr uint32_t ARM32_IMM8_MASK = 0xFFU;
constexpr uint32_t ARM32_IMM16_MASK = 0xFFFFU;
#else
#error "stub.h only supports aarch64, arm and x86_64"
#endif
constexpr size_t STUB_PROTECT_PAGE_COUNT = 2;
constexpr long STUB_DEFAULT_PAGE_SIZE = 4096;

struct FuncStub {
    unsigned char *fn = nullptr;
    unsigned char codeBuf[STUB_CODE_SIZE] = {0};
};

class Stub {
public:
    Stub()
    {
        long pageSize = sysconf(_SC_PAGE_SIZE);
        pageSize_ = pageSize > 0 ? pageSize : STUB_DEFAULT_PAGE_SIZE;
    }

    ~Stub()
    {
        Clear();
    }

    void Clear()
    {
        for (auto &item : result_) {
            Restore(item.second);
            delete item.second;
        }
        result_.clear();
    }

    template<typename T, typename S>
    void Set(T addr, S addrStub)
    {
        unsigned char *fn = AddrOf(addr);
        unsigned char *target = AddrOf(addrStub);
        if (fn == nullptr || target == nullptr) {
            return;
        }
        auto it = result_.find(fn);
        if (it != result_.end()) {
            Restore(it->second);
            delete it->second;
            result_.erase(it);
        }
        auto *stub = new (std::nothrow) FuncStub();
        if (stub == nullptr) {
            return;
        }
        stub->fn = fn;
        std::copy_n(fn, STUB_CODE_SIZE, stub->codeBuf);
        if (mprotect(PageOf(fn), pageSize_ * STUB_PROTECT_PAGE_COUNT, PROT_READ | PROT_WRITE | PROT_EXEC) == -1) {
            delete stub;
            return;
        }
        Patch(fn, target);
        mprotect(PageOf(fn), pageSize_ * STUB_PROTECT_PAGE_COUNT, PROT_READ | PROT_EXEC);
        result_[fn] = stub;
    }

private:
#if defined(__arm__)
    // movw/movt 的高 16 位半字：编码基址 + imm16 的 bit11(i) + bit15~bit12(imm4)
    static uint16_t Arm32MovHighHalfword(uint16_t base, uint16_t imm)
    {
        const uint16_t iBit = static_cast<uint16_t>(
            ((imm >> ARM32_I_BIT_SHIFT) & ARM32_ONE_BIT_MASK) << ARM32_HALFWORD_I_SHIFT);
        return static_cast<uint16_t>(base | iBit | ((imm >> ARM32_IMM4_SHIFT) & ARM32_IMM4_MASK));
    }

    // movw/movt 的低 16 位半字：imm3(bit14~bit12) + Rd(bit11~bit8) + imm8
    static uint16_t Arm32MovLowHalfword(uint16_t imm)
    {
        const uint16_t imm3 = static_cast<uint16_t>(
            ((imm >> ARM32_IMM3_SHIFT) & ARM32_IMM3_MASK) << ARM32_HALFWORD_IMM3_SHIFT);
        const uint16_t rd = static_cast<uint16_t>(ARM32_R12_REG_NO << ARM32_HALFWORD_RD_SHIFT);
        return static_cast<uint16_t>(imm3 | rd | (imm & ARM32_IMM8_MASK));
    }
#endif

    static void Patch(unsigned char *fn, unsigned char *target)
    {
#if defined(__aarch64__)
        auto *code = reinterpret_cast<uint32_t *>(fn);
        code[0] = ARM64_LDR_X_LITERAL_BASE | ARM64_SCRATCH_REG_NO;
        code[1] = ARM64_BR_X_BASE | (ARM64_SCRATCH_REG_NO << ARM64_BR_REG_SHIFT);
        *reinterpret_cast<unsigned long long *>(fn + ARM64_LITERAL_POOL_OFFSET) =
            reinterpret_cast<unsigned long long>(target);
#elif defined(__arm__)
        const uint32_t targetAddr = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(target));
        const uint16_t lowHalf = static_cast<uint16_t>(targetAddr & ARM32_IMM16_MASK);
        const uint16_t highHalf = static_cast<uint16_t>(
            (targetAddr >> ARM32_IMM16_SHIFT) & ARM32_IMM16_MASK);
        const uint16_t code[ARM32_STUB_HALFWORD_COUNT] = {
            Arm32MovHighHalfword(ARM32_MOVW_R12_BASE, lowHalf), Arm32MovLowHalfword(lowHalf),
            Arm32MovHighHalfword(ARM32_MOVT_R12_BASE, highHalf), Arm32MovLowHalfword(highHalf),
            ARM32_BX_R12, ARM32_NOP
        };
        std::copy_n(reinterpret_cast<const unsigned char *>(code), STUB_CODE_SIZE, fn);
#else
        *fn = X86_MOV_R11_OPCODE;
        *(fn + X86_MOV_R11_MODRM_OFFSET) = X86_MOV_R11_MODRM;
        *reinterpret_cast<long long *>(fn + X86_MOV_R11_IMM_OFFSET) = reinterpret_cast<long long>(target);
        *(fn + X86_JMP_R11_OPCODE_OFFSET) = X86_JMP_R11_OPCODE;
        *(fn + X86_JMP_R11_MODRM_OFFSET) = X86_JMP_R11_MODRM;
        *(fn + X86_JMP_R11_TAIL_OFFSET) = X86_JMP_R11_MODRM_TAIL;
#endif
        __builtin___clear_cache(reinterpret_cast<char *>(fn), reinterpret_cast<char *>(fn + STUB_CODE_SIZE));
    }

    void Restore(FuncStub *stub)
    {
        if (stub == nullptr || stub->fn == nullptr) {
            return;
        }
        if (mprotect(PageOf(stub->fn), pageSize_ * STUB_PROTECT_PAGE_COUNT, PROT_READ | PROT_WRITE | PROT_EXEC) == -1) {
            return;
        }
        std::copy_n(stub->codeBuf, STUB_CODE_SIZE, stub->fn);
        __builtin___clear_cache(reinterpret_cast<char *>(stub->fn),
            reinterpret_cast<char *>(stub->fn + STUB_CODE_SIZE));
        mprotect(PageOf(stub->fn), pageSize_ * STUB_PROTECT_PAGE_COUNT, PROT_READ | PROT_EXEC);
    }

    void *PageOf(unsigned char *addr) const
    {
        return reinterpret_cast<void *>(
            reinterpret_cast<uintptr_t>(addr) & ~(static_cast<uintptr_t>(pageSize_) - 1));
    }

    template<typename T>
    static unsigned char *AddrOf(T addr)
    {
        union {
            T src;
            unsigned char *dst;
        } value;
        value.src = addr;
        return value.dst;
    }

    long pageSize_ = STUB_DEFAULT_PAGE_SIZE;
    std::map<unsigned char *, FuncStub *> result_;
};

#endif
