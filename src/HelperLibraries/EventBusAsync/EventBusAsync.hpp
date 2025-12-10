//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of EventBusAsync
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 10.09.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef EVENT_BUS_H_
#define EVENT_BUS_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "HAL/HalTWatch.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define EVENT_BUS_DEBUG                                                    // If uncommented, debug is used

#ifdef EVENT_BUS_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define EVENT_BUS_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define EVENT_BUS_FLUSH() LOG_FLUSH()
#else
    #define EVENT_BUS_LOG(fmt,...)
    #define EVENT_BUS_FLUSH()
#endif

#define EVENT_BUS_USE_PS_RAM
#define EVENT_BUS_MAX_CONSUMERS                     16
#define EVENT_BUS_MAX_PUBLISH_QUEUE                 5
#define EVENT_BUS_DATA_SIZE_IN_BYTES                512


//==============================================================================
// Class
//------------------------------------------------------------------------------
class EventBusAsync
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    String _description;

    void (*_consumerCallback[EVENT_BUS_MAX_CONSUMERS])(void *data, uint32_t sizeOfData);

    struct publishDataStruct
    {
        bool isInitialized;
        bool isUsed;
        void *data;
        uint32_t sizeOfData;
    }_dataToPublish[EVENT_BUS_MAX_PUBLISH_QUEUE];

    TaskHandle_t _consumeTaskhandle;
    static void consumeTask(void * parameter);
    uint32_t _consumersServed;

    SemaphoreHandle_t _publishMutex;
    bool InitializePublishQueueEntry(publishDataStruct *entry);
    void CopyDataIntoPublishQueueEntry(publishDataStruct *entry, void *data, uint32_t sizeOfData);


    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    EventBusAsync(String description);
    ~EventBusAsync(void);
    bool registerConsumerCallback(void (*callback)(void *data, uint32_t sizeOfData));
    bool deleteConsumerCallback(void (*callback)(void *data, uint32_t sizeOfData));
    bool publish(void *data, uint32_t sizeOfData);
};



#endif // EVENT_BUS_H_ //