#include "compat.h"
#include "filemgr.h"

void get_files_info()
{

    Dir dir = openDir("/data");
    // or Dir dir = openDir("/data");
    while (dir.next())
    {
        // Open iSpindel Data file
        Serial.println("File Name : " + dir.fileName());
    }
}