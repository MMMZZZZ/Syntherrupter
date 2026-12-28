/*
 * Files.h
 *
 *  Created on: 08.03.2026
 *      Author: Max Zuidberg
 */

#ifndef FILES_H_
#define FILES_H_


#include "stdbool.h"
#include "stdint.h"
#include "string.h"
#include "InterrupterConfig.h"
#include "System.h"
#include "SD Card/SD.h"
#include "MidiPlayer.h"



class Files
{
public:
    static constexpr int32_t FILES_COUNT_MAX = 200;
    static constexpr int32_t STEM_LEN_MAX    = 64;
    static constexpr int32_t EXT_LEN_MAX     = 8;
    struct File {
        int32_t parent;
        char stem[STEM_LEN_MAX];
        char extension[EXT_LEN_MAX];
    };

    Files();
    virtual ~Files();
    static void init();
    static int32_t loadSorted(
            bool descending = false,
            bool sortByDate = false,
            bool sortByFullPath = false,
            bool sortUseCreationDate = false,
            bool includeSubdirs = false,
            bool includeDirs = false,
            bool mixFoldersFiles = false
            );
    static void setFileNum(int32_t fileNum);
    static int32_t getFileNum()
    {
        return fileNum;
    };
    static int32_t getFileCount()
    {
        return fileCount;
    };
    static char* getFileStem()
    {
        if (fileNum < 0)
        {
            return 0;
        }
        return fileList[fileNum].stem;
    };
    static char* getFileExtension()
    {
        if (fileNum < 0)
        {
            return 0;
        }
        return fileList[fileNum].extension;
    };
    static void open();
    static void play()
    {
        // Make sure a file is open. This is not perfect but good enough.
        if (!player.positionTicks())
        {
            open();
        }
        player.play();
    };
    static void pause()
    {
        player.pause();
    };
    static void stop()
    {
        player.stop();
    };
    static void update()
    {
        player.tick();
    };
private:
    static SDClass sd;
    static MidiPlayer player;
    static bool available;
    static struct File fileList[FILES_COUNT_MAX];
    static int32_t fileNum;
    static int32_t fileCount;
    static uint32_t playerStatus;
    static constexpr uint32_t FILE_PATH_LEN_MAX = 256;
    static char currentFilePath[FILE_PATH_LEN_MAX];
};


#endif /* FILES_H_ */
