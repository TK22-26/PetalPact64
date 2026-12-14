// Build native integer blocks only after the host has verified the cartridge.
// No code cache is written to disk. The hardware runtime owns all memory
// accesses, branches, delay slots, exceptions and device timing.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <sstream>
#include <vector>

#include "rabbitizer.hpp"
#include "recompiler/live_recompiler.h"

#ifdef _WIN32
#define API extern "C" __declspec(dllexport)
#else
#define API extern "C" __attribute__((visibility("default")))
#endif

namespace {
using Word = uint32_t;
constexpr unsigned pageWords = 1024, maxRun = 10;
struct Block {
    std::array<Word, maxRun> words{};
    unsigned count = 0;
    unsigned index = 0;
};

struct Program {
    std::vector<Block> slots;
    N64Recomp::LiveGeneratorOutput native{};
    Program() : slots(1u << 16) {}

    Block& find(Word key) {
        unsigned i = (key * 2654435761u) >> 16;
        while (slots[i].count && slots[i].words[0] != key)
            i = (i + 1) & 65535u;
        return slots[i];
    }
};
std::unique_ptr<Program> program;

// Exclude writes to $zero, trapping arithmetic and reserved encodings.
bool integer(Word w) {
    unsigned op = w >> 26, rs = w >> 21 & 31, rt = w >> 16 & 31;
    unsigned rd = w >> 11 & 31, shift = w >> 6 & 31;
    if (op) return rt && ((op >= 9 && op <= 14) || op == 25 || (op == 15 && !rs));
    if (!rd) return false;
    switch (w & 63) {
        // The live backend's arithmetic right shift can use the high
        // half of a 64-bit register. Let the R4300 handle SRA instead.
        case 0: case 2: return !rs;
        case 33: case 35: case 36: case 37: case 38: case 39:
        case 42: case 43: case 45: case 47: return !shift;
        default: return false;
    }
}

bool compile(Program& p, const uint8_t* image, size_t size) {
    unsigned total = 0;
    for (size_t base = 4096; base + 4096 <= size; base += 4096) {
        std::array<Word, pageWords> page{};
        unsigned calls = 0;
        bool returns = false;
        for (unsigned i = 0; i < pageWords; ++i) {
            auto b = image + base + i * 4;
            Word w = Word(b[0]) << 24 | Word(b[1]) << 16 | Word(b[2]) << 8 | b[3];
            page[i] = w;
            calls += (w >> 20) == 0xc0;
            returns |= w == 0x03e00008u; // jr $ra
        }
        if (base != 4096 && !returns && calls < 4) continue;
        for (unsigned i = 0; i < pageWords;) {
            if (!integer(page[i])) {
                ++i;
                continue;
            }
            unsigned start = i++;
            while (i < pageWords && i - start < maxRun && integer(page[i])) ++i;
            auto& block = p.find(page[start]);
            if (!block.count) {
                if (++total > p.slots.size()/2) return false;
                block.count = i - start;
                std::copy_n(page.begin() + start, block.count, block.words.begin());
            } else {
                // Multiple overlays can share only the prefix of a run.
                unsigned n = 1;
                while (n < block.count && start+n < i && block.words[n] == page[start+n]) ++n;
                block.count = n;
            }
        }
    }
    if (!total) return false;

    // Match N64Recomp's CLI decoder. Retain the actual opcodes instead of
    // rendering aliases such as move and not, which have no separate emitter.
    RabbitizerConfig_Cfg.pseudos.pseudoMove = false;
    RabbitizerConfig_Cfg.pseudos.pseudoNot = false;
    N64Recomp::Context context{};
    context.sections.resize(1);
    context.section_functions.resize(1);
    auto& section = context.sections.front();
    section.name = ".text";
    section.ram_addr = 0x80000000u;
    section.rom_addr = 0;
    section.executable = true;
    section.relocatable = false;
    for (auto& block : p.slots) {
        if (!block.count) continue;
        unsigned offset = static_cast<unsigned>(context.rom.size());
        unsigned addr = section.ram_addr + offset;
        block.index = static_cast<unsigned>(context.functions.size());
        for (unsigned i = 0; i < block.count; ++i) {
            Word w = block.words[i];
            for (int shift = 24; shift >= 0; shift -= 8)
                context.rom.push_back(static_cast<uint8_t>(w >> shift));
        }
        std::vector<Word> words(block.count);
        std::memcpy(words.data(), context.rom.data() + offset, block.count * 4);
        context.functions_by_vram[addr].push_back(block.index);
        context.section_functions.front().push_back(block.index);
        section.function_addrs.push_back(addr);
        context.functions.emplace_back(addr, offset, words, "block_" + std::to_string(block.index), 0);
    }
    section.size = static_cast<unsigned>(context.rom.size());
    N64Recomp::LiveGeneratorInputs inputs{};
    N64Recomp::LiveGenerator generator{total, inputs};
    std::vector<std::vector<uint32_t>> statics(1);
    for (unsigned i = 0; i < total; ++i) {
        std::ostringstream sink;
        if (!N64Recomp::recompile_function_live(generator, context, i, sink, statics, true))
            return false;
        generator.emit_return(context, i);
    }
    p.native = generator.finish();
    return p.native.good && p.native.functions.size() == total;
}
}

API int n64_prepare(const uint8_t* rom, size_t size) {
    if (!rom || size != 8u * 1024 * 1024) return 0;
    try {
        auto next = std::make_unique<Program>();
        if (!compile(*next, rom, size)) return 0;
        program = std::move(next);
        return 1;
    } catch (...) {
        return 0;
    }
}

API unsigned n64_dispatch(uint32_t pc, int64_t* regs, uint32_t* ram) {
    if (!program || (pc & 0xdf800003u) != 0x80000000u) return 0;
    auto code = ram + ((pc & 0x7fffffu) >> 2);
    const auto& block = program->find(*code);
    // Check every word against the current overlay before touching a register.
    if (!block.count || (pc & 4095) + block.count*4 > 4096 ||
        std::memcmp(code, block.words.data(), block.count*4) != 0) return 0;
    static_assert(offsetof(recomp_context, r31) == 31 * sizeof(int64_t));
    thread_local recomp_context ctx{};
    std::memcpy(&ctx, regs, 32 * sizeof(int64_t));
    program->native.functions[block.index](reinterpret_cast<uint8_t*>(ram), &ctx);
    std::memcpy(regs, &ctx, 32 * sizeof(int64_t));
    return block.count;
}
