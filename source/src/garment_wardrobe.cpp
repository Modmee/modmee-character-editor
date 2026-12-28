// SPDX-License-Identifier: GPL-3.0-or-later
// Optional offline authoring tool. Read one current Garment Studio entry and
// write a fresh, manifest-only ViceFramework v1 draft. See GARMENT-STUDIO.md.
#include "garment_studio/gs_wardrobe_export.hpp"
using namespace mgs::wardrobe_export;
#ifdef _WIN32
int wmain(int argc, wchar_t** argv)
#else
int main(int argc, char** argv)
#endif
{
    try {
        std::vector<std::string> args;
        for (int i = 1; i < argc; ++i) args.push_back(mgs::u8(std::filesystem::path(argv[i])));
        if (args.size() == 1 && args[0] == "--help") {
            puts(usage);
            return 0;
        }
        draft(args);
        return 0;
    } catch (const std::exception& ex) {
        fprintf(stderr, "No draft: %s\n", ex.what());
        return 1;
    }
}
