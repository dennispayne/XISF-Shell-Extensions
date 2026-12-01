#include <XISFParser.h>
#include <ConstellationDB.h>

#include <Windows.h>
#include <cstdio>
#include <fstream>
#include <iostream>

int main()
{
    const std::string xml =
        "<xisf><Image><FITSKeyword name=\"OBJECT\" value=\"M31\"/></Image></xisf>";
    const auto parse = [&xml] {
        return xisf::XISFParser::ParseXMLString(xml);
    };

    char tempDir[MAX_PATH]{};
    char path[MAX_PATH]{};
    const DWORD tempDirLength = GetTempPathA(MAX_PATH, tempDir);
    if (tempDirLength == 0 || tempDirLength >= MAX_PATH ||
        GetTempFileNameA(tempDir, "xis", 0, path) == 0 || std::remove(path) != 0) {
        std::cerr << "Could not create a temporary catalog path\n";
        return 1;
    }

    if (xisf::ConstellationDB::LoadFromCSV(path)) {
        std::cerr << "A missing catalog must not load successfully\n";
        return 1;
    }
    {
        std::ofstream file(path, std::ios::binary);
        const auto size = static_cast<unsigned>(xml.size());
        const unsigned char preamble[] = {
            'X', 'I', 'S', 'F', '0', '1', '0', '0',
            static_cast<unsigned char>(size), static_cast<unsigned char>(size >> 8),
            static_cast<unsigned char>(size >> 16), static_cast<unsigned char>(size >> 24),
            0, 0, 0, 0
        };
        file.write(reinterpret_cast<const char*>(preamble), sizeof(preamble));
        file.write(xml.data(), static_cast<std::streamsize>(xml.size()));
        if (!file) return 1;
    }
    const auto parsedFile = xisf::XISFParser::ParseFile(path);
    std::remove(path);
    auto before = parse();
    if (!before.ok() || before.metadata.getFITSValue("OBJECT") != "M31" ||
        !parsedFile.ok() || parsedFile.metadata.getFITSValue("OBJECT") != "M31" ||
        !xisf::ConstellationDB::Identify(10.0, 40.0).empty()) {
        std::cerr << "Metadata parsing must work before loading constellation data\n";
        return 1;
    }

    {
        std::ofstream file(path);
        file << "B,0,24,-90,And\nN,And,Andromeda\n";
        if (!file) return 1;
    }
    const bool loaded = xisf::ConstellationDB::LoadFromCSV(path);
    std::remove(path);
    auto after = parse();
    if (!loaded || xisf::ConstellationDB::Identify(10.0, 40.0) != "And" ||
        xisf::ConstellationDB::FullName("And") != "Andromeda" ||
        xisf::ConstellationDB::LoadFromCSV(path) ||
        xisf::ConstellationDB::Identify(10.0, 40.0) != "And" ||
        !after.ok() || after.metadata.getFITSValue("OBJECT") != "M31") {
        std::cerr << "Constellation lookup or metadata parsing failed\n";
        return 1;
    }
    return 0;
}
