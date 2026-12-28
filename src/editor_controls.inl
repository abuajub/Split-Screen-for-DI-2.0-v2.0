// Bind the editor's placement action to the same keyboard inputs plus physical A.
namespace editor_controls {
constexpr uint32_t kReadAsset = 0x41e150, kReadTableCall = 0x73e195;
constexpr uint32_t kAllocateAsset = 0x40a000, kReleaseAsset = 0x419370;
using Bytes = std::vector<uint8_t>;

static uint32_t ReadWord(const uint8_t* bytes) {
    return uint32_t(bytes[0]) << 24 | uint32_t(bytes[1]) << 16 | uint32_t(bytes[2]) << 8 | bytes[3];
}

static void WriteWord(uint8_t* bytes, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) bytes[i] = uint8_t(value >> (24 - i * 8));
}

static Bytes AddPlacementBinding(const uint8_t* data, size_t size) {
    constexpr unsigned sheetOffset = 12, sheetHeaderSize = 24, cols = 22, rowSize = cols * 4;
    constexpr unsigned idColumn = 1, contextColumn = 8, typeColumn = 11, input1 = 13, input2 = 14, nameColumn = 19;
    constexpr uint32_t empty = 0xffbaddef;
    if (size < sheetOffset + sheetHeaderSize || memcmp(data, "XLDB", 4) ||
        ReadWord(data + 4) != 2 || ReadWord(data + 8) != 1) return {};
    const auto* sheet = data + sheetOffset;
    const uint32_t rowCount = ReadWord(sheet), poolOffset = ReadWord(sheet + 16), rowsOffset = ReadWord(sheet + 20);
    if (ReadWord(sheet + 4) != cols || ReadWord(sheet + 8) || ReadWord(sheet + 12) != sheetHeaderSize ||
        poolOffset < sheetHeaderSize + cols || rowsOffset <= poolOffset ||
        rowsOffset > size - sheetOffset || rowCount < 3 ||
        size - sheetOffset - rowsOffset != uint64_t(rowCount) * rowSize) return {};

    const auto* pool = sheet + poolOffset;
    const size_t poolSize = rowsOffset - poolOffset;
    const auto text = [&](uint32_t offset) -> std::string_view {
        if (offset >= poolSize) return {};
        auto* start = reinterpret_cast<const char*>(pool + offset);
        auto* end = static_cast<const char*>(memchr(start, '\0', poolSize - offset));
        return end ? std::string_view(start, size_t(end - start)) : std::string_view();
    };
    const auto* rows = sheet + rowsOffset;
    const auto cell = [](const uint8_t* row, unsigned column) { return ReadWord(row + 4 * column); };
    const auto* header = rows + rowSize;
    if (text(cell(header, contextColumn)) != "Contexts" || text(cell(header, typeColumn)) != "ControlType" ||
        text(cell(header, input1)) != "Input1" || text(cell(header, input2)) != "Input2" ||
        text(cell(header, nameColumn)) != "Name") return {};

    const uint8_t* place = nullptr;
    const uint8_t* ok = nullptr;
    const uint8_t* combo = nullptr;
    const uint8_t* pad = nullptr;
    uint32_t maxId = 0;
    for (unsigned i = 2; i < rowCount; ++i) {
        const auto* row = rows + i * rowSize;
        auto name = text(cell(row, nameColumn));
        if (name == "UI_RBN_TB_OK_filter_Win32" || name == "RBN_TB_OK_Win32") return {};
        if (name == "UI_RBN_TB_PLACE_filter") place = row;
        if (name == "UI_OK_filter") ok = row;
        if (name == "OK") combo = row;
        if (name == "A_Button_Win32") pad = row;
        const uint32_t id = cell(row, idColumn);
        if (id != empty && id > maxId) maxId = id;
    }
    if (!place || !ok || !combo || !pad || maxId > 0xffff - 2 ||
        cell(place, input1) != cell(ok, idColumn) || text(cell(ok, typeColumn)) != "Filter" ||
        text(cell(combo, contextColumn)) != "" || text(cell(pad, typeColumn)) != "Button") return {};

    constexpr char names[] = "RBN_TB_OK_Win32\0UI_RBN_TB_OK_filter_Win32\0Combo Any";
    constexpr size_t paddedSize = (sizeof names + 3) & ~size_t(3);
    constexpr unsigned filterName = sizeof "RBN_TB_OK_Win32";
    constexpr unsigned comboType = filterName + sizeof "UI_RBN_TB_OK_filter_Win32";
    Bytes patched(size + paddedSize + rowSize * 2, 0);
    const size_t dataStart = sheetOffset + rowsOffset;
    memcpy(patched.data(), data, dataStart);
    memcpy(patched.data() + dataStart, names, sizeof names);
    auto* newRows = patched.data() + dataStart + paddedSize;
    memcpy(newRows, rows, rowCount * rowSize);
    auto* newCombo = newRows + rowCount * rowSize;
    auto* newFilter = newCombo + rowSize;
    memcpy(newCombo, combo, rowSize);
    memcpy(newFilter, ok, rowSize);
    WriteWord(patched.data() + sheetOffset, rowCount + 2);
    WriteWord(patched.data() + sheetOffset + 20, rowsOffset + paddedSize);
    WriteWord(newRows + (place - rows) + input1 * 4, maxId + 2);
    WriteWord(newCombo + idColumn * 4, maxId + 1);
    WriteWord(newCombo + nameColumn * 4, uint32_t(poolSize));
    WriteWord(newCombo + typeColumn * 4, uint32_t(poolSize + comboType));
    WriteWord(newCombo + input1 * 4, cell(ok, input1));
    WriteWord(newCombo + input2 * 4, cell(pad, idColumn));
    WriteWord(newFilter + idColumn * 4, maxId + 2);
    WriteWord(newFilter + nameColumn * 4, uint32_t(poolSize + filterName));
    WriteWord(newFilter + input1 * 4, maxId + 1);
    return patched;
}

static void* __cdecl ReadTable(const char* name, unsigned* size, int a3, int a4, int heap, int a6) {
    void* buffer = At<void*(__cdecl*)(const char*, unsigned*, int, int, int, int)>(kReadAsset)(name, size, a3, a4, heap, a6);
    if (!buffer || !size || !name || !Readable(buffer, *size)) return buffer;
    Bytes patched;
    if (strstr(name, "user_interface_controls")) {
        patched = AddPlacementBinding(static_cast<const uint8_t*>(buffer), *size);
    } else if (strstr(name, "avatar_controls_")) {
        const bool pad = strstr(name, "x360") || strstr(name, "X360");
        if (pad ? settings::action_bindings::padReady : settings::action_bindings::keyboardReady)
            patched = settings::action_bindings::table::Patch(static_cast<const uint8_t*>(buffer), *size, pad);
        if (patched.empty()) Log("SKIP gameplay control table extension: %s", name);
    } else {
        return buffer;
    }
    if (patched.empty()) return buffer;

    // The cache releases assets through the game's allocator. Use the same
    // heap ID that the original read received from the table loader.
    void* replacement = At<void*(__cdecl*)(size_t, int)>(kAllocateAsset)(patched.size(), heap);
    if (!replacement) return buffer;
    memcpy(replacement, patched.data(), patched.size());
    At<void(__cdecl*)(void*)>(kReleaseAsset)(buffer);
    *size = static_cast<unsigned>(patched.size());
    Log("Control table extended: %s", name);
    return replacement;
}
} // namespace editor_controls
