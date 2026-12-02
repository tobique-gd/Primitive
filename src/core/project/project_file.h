#pragma once

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace Primitive
{
    struct ProjectFile
    {
        int format_version = 1;
        std::string engine_version = "0.1.0";

        bool save(const std::filesystem::path& path) const
        {
            std::ofstream file(path);

            if (!file)
                return false;

            file << "format_version=" << format_version << '\n';
            file << "engine_version=" << engine_version << '\n';

            return file.good();
        }

        bool load(const std::filesystem::path& path)
        {
            std::ifstream file(path);

            if (!file)
                return false;

            ProjectFile parsed;
            std::string line;

            while (std::getline(file, line))
            {
                const size_t separator = line.find('=');

                if (separator == std::string::npos)
                    continue;

                const std::string key = line.substr(0, separator);
                const std::string value = line.substr(separator + 1);

                if (key == "format_version")
                    parsed.format_version = std::atoi(value.c_str());

                if (key == "engine_version")
                    parsed.engine_version = value;
            }

            if (parsed.format_version <= 0)
                return false;

            *this = parsed;

            return true;
        }
    };
}
