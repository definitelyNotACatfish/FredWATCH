//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of json_loader
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Wednesday January 5th 2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef JSON_LOADER_H_
#define JSON_LOADER_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "HelperLibraries/ArduinoJson/ArduinoJson.h"


//==============================================================================
// Define
//------------------------------------------------------------------------------
//#define JSON_LOADER_DEBUG                                                  // If uncommented, debug is used

#ifdef JSON_LOADER_DEBUG                                                   // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define JSON_LOADER_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define JSON_LOADER_FLUSH() LOG_FLUSH()
#else
    #define JSON_LOADER_LOG(fmt,...)
    #define JSON_LOADER_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class JsonLoader 
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    String _filename;                                        // Store filename
    char *_filedata;                                         // Store filedata, because jsonDoc is only a pointer


    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    void operator=(JsonLoader const&) = delete;   		   // We don't want new accessible
    JsonLoader();                                          // Constructor is public
    ~JsonLoader();                                         // Deconstructor is public
     
    bool load(char* Filename, JsonDocument &doc);          // Opens a json file (/path/filename.jsn) and parses it into jsonDoc; Returns true if ok, false if not. filedata is a pointer passed to store the location to the allocated memory
    bool save(JsonDocument &doc);                          // Writes data from jsonDoc into the file; true = ok, false = error
    void unload();                                         // Unloads occupied memory
};




#endif // JsonLoader_H_ //


