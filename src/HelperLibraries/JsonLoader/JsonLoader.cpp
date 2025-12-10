//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of jsonLoader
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


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "JsonLoader.hpp"
#include "HAL/HalTWatch.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------


//==============================================================================
// Constructors
//------------------------------------------------------------------------------
JsonLoader::JsonLoader() : 
_filename(""),_filedata(NULL)
{
}

JsonLoader::~JsonLoader()
{
  unload();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
bool JsonLoader::load(char *filename, JsonDocument &doc)
{
  File32 tmp;

  _filename = filename;                                                                 // Save filename for later

  if(HalTWatch::getInstance()->sdCard.exists(_filename)==false)                        // Check if settings file exist
  {
    JSON_LOADER_LOG("JSON Loader: Could not find \"%s\" on the sd card to load from",_filename);
    unload();
    return false;
  }

  tmp = HalTWatch::getInstance()->sdCard.open(_filename, FILE_READ);                   // Open file

  if(tmp.size() > doc.capacity())
  {
    JSON_LOADER_LOG("JSON Loader: Size of passed DynamicJsonDocument is not big enough. Must be be at least %u bytes",tmp.size());
    unload();
    return false;
  }
  
  // +1 byte needed to 0 terminate
  _filedata = (char*) ps_malloc(tmp.size()+1);                                 // Occupy space in psram
  memset(_filedata,0,tmp.size()+1);                                            // Reset memory

  JSON_LOADER_LOG("JSON Loader: filesize %u",tmp.size());

  tmp.readBytes(_filedata,tmp.size());                                       // Read it  
  tmp.close();                                                               // Close file

  JSON_LOADER_LOG("JSON Loader: \"%s\"",_filedata);
  JSON_LOADER_FLUSH();

  // Deseralize the JSON, return true if ok, else false
  return deserializeJson(doc,_filedata) == DeserializationError::Ok ? true : false;
}

bool JsonLoader::save(JsonDocument &doc)
{
  File32 tmp;
  char *memoryPtr;
  DateTime dt = HalTWatch::getInstance()->currentRtcTimestamp;

  if(doc == NULL) { return false; }

  uint32_t jsonSizePretty = measureJsonPretty(doc)+1;                         // Get size of pretty json in bytes +1 for null terminator
  
  memoryPtr = (char*) ps_malloc(jsonSizePretty);                              // Occupy space in psram

  if(!memoryPtr)
  {
    JSON_LOADER_LOG("JSON Loader: Couldn't save JsonDocument to file \"%s\". Couldn't allocate enough RAM memory",_filename);
    return false;
  }

  uint32_t serializedSize = serializeJsonPretty(doc, memoryPtr, jsonSizePretty);                          // Serialize the json doc in byte array

  tmp = HalTWatch::getInstance()->sdCard.open(_filename, O_RDWR | O_CREAT | O_TRUNC);   // Open file
  tmp.write((const uint8_t*)memoryPtr, serializedSize);                      // write it
  tmp.timestamp(T_CREATE | T_ACCESS | T_WRITE, dt.year(), dt.month(), dt.day(), dt.hour(), dt.minute(), dt.second());
  tmp.close();                                                                // Close file

  free(memoryPtr);                                                            // Free ram from temporary file data, after it got written to sd card

  JSON_LOADER_LOG("JSON Loader: Saving external JsonDocument to file \"%s\"",_filename);

  return true;
}

void JsonLoader::unload()
{
  // Reset filename
  _filename = "";

  // Free filedata ps ram memory
  if(_filedata)
  {
    free(_filedata);
    _filedata = NULL;
  }
}