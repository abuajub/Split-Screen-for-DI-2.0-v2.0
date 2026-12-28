// Select render-only effect flags for both viewports without writing the game's video settings.
extern "C" {
__attribute__((used)) const int* ssmod_render_view_count;

// Native layout: dynamic resolution, motion blur, bloom, depth of field, FXAA, SSAO.
// The index encodes the two flags we keep: dynamic resolution (bit 0) and FXAA (bit 1).
__attribute__((used)) extern const uint8_t ssmod_split_effects[4][8] = {
    {0, 0, 0, 0, 0, 0},
    {1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0},
    {1, 0, 0, 0, 1, 0},
};
}

// ECX holds the game's current effect flags. Only ECX may change.
extern "C" __attribute__((naked)) void SSModSelectSplitEffects() {
    asm volatile(
        "pushf\n\tpush %eax\n\tpush %edx\n\t"
        "mov _ssmod_render_view_count, %eax\n\tcmpl $2, (%eax)\n\tjne 1f\n\t"
        "xor %eax, %eax\n\txor %edx, %edx\n\t"
        "cmpb $0, (%ecx)\n\tsetne %al\n\tcmpb $0, 4(%ecx)\n\tsetne %dl\n\t"
        "lea (%eax,%edx,2), %eax\n\tlea _ssmod_split_effects(,%eax,8), %ecx\n\t"
        "1: pop %edx\n\tpop %eax\n\tpopf\n\tret");
}

extern "C" __attribute__((naked)) void SSModSplitEffectPasses() {
    asm volatile(
        "add $0x134, %esi\n\tpush %ecx\n\tmov %esi, %ecx\n\t"
        "call _SSModSelectSplitEffects\n\tmov %ecx, %esi\n\tpop %ecx\n\tret");
}

extern "C" __attribute__((naked)) void SSModSplitPostShader() {
    asm volatile("lea 0x134(%ecx), %ecx\n\tjmp _SSModSelectSplitEffects");
}

static void InstallSplitScreenPerformance() {
    constexpr size_t length = 6;
    const struct {
        uint32_t address;
        uint8_t original[length];
        void (*replacement)();
    } sites[] = {
        {0xaf98fa, {0x81, 0xc6, 0x34, 0x01, 0x00, 0x00}, SSModSplitEffectPasses},
        {0xad1615, {0x8d, 0x89, 0x34, 0x01, 0x00, 0x00}, SSModSplitPostShader},
    };

    for (const auto& site : sites) {
        const auto* code = At<const uint8_t*>(site.address);
        if (!Readable(code, length) || memcmp(code, site.original, length)) {
            Log("SKIP split-screen performance: incompatible renderer at %08x", site.address);
            return;
        }
    }

    auto* effectPasses = At<uint8_t*>(sites[0].address);
    auto* postShader = At<uint8_t*>(sites[1].address);
    DWORD passesProtection, shaderProtection;
    if (!VirtualProtect(effectPasses, length, PAGE_EXECUTE_READWRITE, &passesProtection)) {
        Log("SKIP split-screen performance: cannot patch effect passes");
        return;
    }
    if (!VirtualProtect(postShader, length, PAGE_EXECUTE_READWRITE, &shaderProtection)) {
        VirtualProtect(effectPasses, length, passesProtection, &passesProtection);
        Log("SKIP split-screen performance: cannot patch post-processing shader");
        return;
    }

    ssmod_render_view_count = At<const int*>(game::kViewCount);
    for (const auto& site : sites) {
        auto* code = At<uint8_t*>(site.address);
        const auto offset = reinterpret_cast<uintptr_t>(site.replacement) - reinterpret_cast<uintptr_t>(code + 5);
        uint8_t patch[length] = {0xe8, 0, 0, 0, 0, 0x90};
        memcpy(patch + 1, &offset, 4);
        memcpy(code, patch, length);
        FlushInstructionCache(GetCurrentProcess(), code, length);
    }
    VirtualProtect(postShader, length, shaderProtection, &shaderProtection);
    VirtualProtect(effectPasses, length, passesProtection, &passesProtection);
    Log("Split-screen performance mode installed");
}
