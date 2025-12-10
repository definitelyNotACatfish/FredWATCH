//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Arduino.h"
#include "customPanicHandler.h"
#include "esp_rom_sys.h"
#include "esp_private/panic_internal.h"
#include "esp_private/panic_reason.h"


RTC_NOINIT_ATTR bool saveException;
RTC_NOINIT_ATTR char exceptionCause[20];
RTC_NOINIT_ATTR char exceptionReason[64];
RTC_NOINIT_ATTR char description[64];
RTC_NOINIT_ATTR uint32_t core;
RTC_NOINIT_ATTR uint32_t exceptionAddress;
RTC_NOINIT_ATTR char panicCause[25];        // see PANIC_RSN_INTWDT_CPU0 for example panic_reason.h
RTC_NOINIT_ATTR uint32_t backTrace[100];    // even is PC, odd is SP

//==============================================================================
// Functions
//------------------------------------------------------------------------------
const char *resolvePanicCause(uint32_t panicReason)
{
    #if PANIC_RSN_MAX != 7
        #error The maximum number of panic reasons have changed, please check the function here, if the stringification matches
    #endif

    switch(panicReason)
    {
        case PANIC_RSN_NONE:
            return "None (0)";

        case PANIC_RSN_DEBUGEXCEPTION:
            return "Debug exception (1)";

        case PANIC_RSN_DOUBLEEXCEPTION:
            return "Double exception (2)";

        case PANIC_RSN_KERNELEXCEPTION:
            return "Kernel exception (3)";

        case PANIC_RSN_COPROCEXCEPTION:
            return "Copro exeption (4)";

        case PANIC_RSN_INTWDT_CPU0:
            return "Intertup WDT CPU0 (5)";

        case PANIC_RSN_INTWDT_CPU1:
            return "Intertup WDT CPU1 (6)";

        case PANIC_RSN_CACHEERR:
            return "Cache error (7)";

        default:
            return "Couldn't resolve";
    }
}


const char *resolveExceptionCause(panic_exception_t exceptionCause)
{
    switch (exceptionCause)
    {
        case PANIC_EXCEPTION_DEBUG:
            return "Debug";    

        case PANIC_EXCEPTION_IWDT:
            return "Interrupt WDT";    

        case PANIC_EXCEPTION_TWDT:
            return "Task WDT";    

        case PANIC_EXCEPTION_ABORT:
            return "Abort";    

        case PANIC_EXCEPTION_FAULT:
            return "Fault";    

        default:
            return "Couldn't resolve";
    }
}


void resetLastPanicData(void)
{
    saveException = 0;
    memset(exceptionCause, 0, sizeof(exceptionCause));
    memset(exceptionReason, 0, sizeof(exceptionReason));
    memset(description, 0, sizeof(description));
    core = 0;
    exceptionAddress = 0;
    memset(panicCause, 0, sizeof(panicCause));
    memset(backTrace, 0, sizeof(backTrace));
}


void putEntryIntoBacktrace(uint32_t arrayPosition, uint32_t pc, uint32_t sp)
{
    if (pc & 0x80000000) 
        { pc = (pc & 0x3fffffff) | 0x40000000; }
    
    backTrace[arrayPosition] = pc;
    backTrace[arrayPosition+1] = sp;
}


extern "C" void __real_esp_panic_handler(panic_info_t *info);
extern "C" void __wrap_esp_panic_handler (panic_info_t *info)
{
    resetLastPanicData();

    strncpy(exceptionCause, resolveExceptionCause(info->exception), sizeof(exceptionCause)-1);
    strncpy(exceptionReason, info->reason, sizeof(exceptionReason)-1);
    strncpy(description, info->reason, sizeof(description)-1);
    core = info->core;
    exceptionAddress = (uint32_t)(info->addr);
    strncpy(panicCause, resolvePanicCause(panic_get_cause(info->frame)), sizeof(panicCause)-1);
    saveException = true;

    // This is stolen from https://github.com/pycom/pycom-esp-idf/blob/master/components/esp32/panic.c#L109
    uint32_t i = 0, pc = ((XtExcFrame*)(info->frame))->pc, sp = ((XtExcFrame*)(info->frame))->a1;
    /* Do not check sanity on first entry, PC could be smashed. */
    putEntryIntoBacktrace(i, pc, sp);
    pc = ((XtExcFrame*)(info->frame))->a0;
    while (i++ < 100)
    {
        uint32_t psp = sp;
        if (!esp_stack_ptr_is_sane(sp) || i++ > 100)
            { break; }

        sp = *((uint32_t *) (sp - 0x10 + 4));
        putEntryIntoBacktrace(i, pc - 3, sp); // stack frame addresses are return addresses, so subtract 3 to get the CALL address
        pc = *((uint32_t *) (psp - 0x10));
        if (pc < 0x40000000)
            { break; }
    }

    __real_esp_panic_handler(info);
}


String generateNewFileWithPath(void)
{
    DateTime dateTime = HalTWatch::getInstance()->currentRtcTimestamp;
    char dateTimeStringified[16] = {0};
    String panicLogFilePath(CUSTOM_PANIC_HANDLER_BASE_PATH);

    snprintf(&dateTimeStringified[0], sizeof(dateTimeStringified), "%02u%02u%04u.log", dateTime.day(), dateTime.month(), dateTime.year());
    panicLogFilePath.concat(dateTimeStringified);

    return panicLogFilePath;
}


void saveEntryToFile(String filePath)
{
    DateTime dt = HalTWatch::getInstance()->currentRtcTimestamp;
    File32 exceptionLogFile = HalTWatch::getInstance()->sdCard.open(filePath, O_CREAT | O_RDWR | O_APPEND);
    
    uint8_t fileFlags = T_ACCESS | T_WRITE;
    if(HalTWatch::getInstance()->sdCard.exists(filePath))
        { fileFlags |= T_CREATE; }

    exceptionLogFile.timestamp(fileFlags, dt.year(), dt.month(), dt.day(), dt.hour(), dt.minute(), dt.second());
    exceptionLogFile.printf("Exception happend at %s\n", HalTWatch::getInstance()->currentRtcTimestamp.timestamp().c_str());
    exceptionLogFile.printf("Exception cause: \"%s\"\n", exceptionCause);
    exceptionLogFile.printf("Exception reason \"%s\"\n", exceptionReason);
    exceptionLogFile.printf("Description: \"%s\"\n", description);
    exceptionLogFile.printf("Core: %u\n", core);
    exceptionLogFile.printf("Exception address: 0x%08X\n", exceptionAddress);
    exceptionLogFile.printf("Panic cause: %s\n", panicCause);
    exceptionLogFile.print("Backtrace: ");
    for(uint32_t g=0; g < (sizeof(backTrace) / sizeof(uint32_t)); g+=2)
    {
        if(backTrace[g] == 0 && backTrace[g+1] == 0)
            { break; }
        exceptionLogFile.printf("0x%08X:0x%08X ", backTrace[g], backTrace[g+1]);
    }
    exceptionLogFile.print("\n\n");
    exceptionLogFile.close();

    CUSTOM_PANIC_HANDLER_LOG("Custom panic handler: Saved to \"%s\"", filePath.c_str());
    
    resetLastPanicData();
}


void saveLastPanicToLog(void)
{
    if(!saveException)
        { return; }
    
    saveException = false;

    // Check if values are out of bond, happens normally when ESP freshly flashed, init memory afterwards
    if(core > 1)
    {
        resetLastPanicData();
        CUSTOM_PANIC_HANDLER_LOG("Custom panic handler: Entry seems corrupted, has the ESP previuosly been flashed?");
        return;
    }

    saveEntryToFile(generateNewFileWithPath());   
}

