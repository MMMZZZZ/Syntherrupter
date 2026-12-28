/*
 * Files.cpp
 *
 *  Created on: 08.03.2026
 *      Author: Max Zuidberg
 */

#include <Files.h>


SDClass Files::sd;
MidiPlayer Files::player;
bool Files::available;
struct Files::File Files::fileList[Files::FILES_COUNT_MAX];
int32_t Files::fileNum;
int32_t Files::fileCount;
uint32_t Files::playerStatus;
char Files::currentFilePath[Files::FILE_PATH_LEN_MAX];


Files::Files()
{
    // TODO Auto-generated constructor stub

}

Files::~Files()
{
    // TODO Auto-generated destructor stub
}


void Files::init()
{
    available = sd.begin();
    if (available)
    {
        fileCount = 0;
    }
    else
    {
        fileCount = -1;
    }
    fileNum = -1;
}

int32_t Files::loadSorted(
        bool descending,
        bool sortByDate,
        bool sortByFullPath,
        bool sortUseCreationDate,
        bool includeSubdirs,
        bool includeDirs,
        bool mixFoldersFiles
        )
{
    if (!available)
    {
        fileCount = -1;
        return fileCount;
    }

    fileCount = 0;
    fileNum = -1;

    auto cwd = sd.open("/");
    int32_t parent = 0;

    while (fileCount < FILES_COUNT_MAX)
    {
        auto f = cwd.openNextFile();

        if (!f.name()[0])
        {
            // Reached end of directory
            break;
        }
        if (f.isDirectory())
        {
            // Only interested in files.
            continue;
        }

        auto& entry = fileList[fileCount++];

        int32_t extensionStart = -1;
        bool nameLengthOk = false;
        for (int32_t i = 0; i < STEM_LEN_MAX - 1; i++)
        {
            auto c = f.name()[i];
            entry.stem[i] = c;
            // null = end of string
            if (!c)
            {
                nameLengthOk = true;
                break;
            }
            if (c == '.')
            {
                extensionStart = i;
            }
        }
        if (!nameLengthOk)
        {
            fileCount--;
            continue;
        }
        // Cut and paste extension
        for (int32_t i = 0; i < EXT_LEN_MAX - 1; i++)
        {
            auto& c = entry.stem[extensionStart + i];
            entry.extension[i] = c;
            if (!c)
            {
                break;
            }
            c = 0;
        }
        entry.parent = parent;
    }

    return fileCount;
}

void Files::setFileNum(int32_t fileNum)
{
    stop();
    if (fileNum >= fileCount)
    {
        Files::fileNum = -1;
    }
    else
    {
        Files::fileNum = fileNum;
    }
}

void Files::open()
{
    if (fileNum < 0)
    {
        return;
    }
    currentFilePath[0] = '/';
    currentFilePath[1] = 0;
    static_assert(STEM_LEN_MAX + EXT_LEN_MAX <= FILE_PATH_LEN_MAX + 1, "File stem + ext exceed file path size limit.");
    strncat(currentFilePath, fileList[fileNum].stem, STEM_LEN_MAX);
    strncat(currentFilePath, fileList[fileNum].extension, EXT_LEN_MAX);
    auto f = sd.open(currentFilePath);
    player.open(f);
}
