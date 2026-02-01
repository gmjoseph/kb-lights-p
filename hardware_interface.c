/*
 * Turns N LEDs on or off for the specific EXPECTED_MANUFACTURER keyboard (defined below).
 *
 * Steps:
 * - Open the HIDManager
 * - Enumerate keyboard devices
 * - Find LEDs on the keyboard devices
 *
 * Docs:
 * Usage pages (e.g. LEDs) https://developer.apple.com/documentation/hiddriverkit/3201477-usage_pages
 * HID: https://developer.apple.com/library/mac/documentation/DeviceDrivers/Conceptual/HID/new_api_10_5/tn2187.html
 * More HID: https://developer.apple.com/documentation/iokit/iohidmanager_h
 * CF Memory Ownership: https://developer.apple.com/library/archive/documentation/CoreFoundation/Conceptual/CFMemoryMgmt/Concepts/Ownership.html#//apple_ref/doc/uid/20001148-103029
 *
 * Example Code:
 * Device Matching and Connect/Disconnect/Input Value handling: https://gist.github.com/GaretJax/3783042
 * Creating CFDictionary: https://developer.apple.com/library/archive/documentation/CoreFoundation/Conceptual/CFCollections/Articles/creating.html
 * More on manipulating LEDs (from Amit Singh): https://gist.github.com/Leask/5454557
 * Usage tables, there is one for scroll lock: https://opensource.apple.com/source/IOHIDFamily/IOHIDFamily-247/IOHIDFamily/IOHIDUsageTables.h.auto.html
 * HID Samples: https://developer.apple.com/library/mac/documentation/DeviceDrivers/Conceptual/HID/samples/samples.html#//apple_ref/doc/uid/TP40000970-CH212-SW2
 *
 */

#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/hid/IOHIDElement.h>
#include <IOKit/hid/IOHIDKeys.h>
#include <IOKit/hid/IOHIDLib.h>
#include <IOKit/hid/IOHIDManager.h>
#include "hardware_interface.h"

// Kinesis Freestyle Pro
#define EXPECTED_MANUFACTURER "Kinesis"
// the device reports 4 usable LEDs (and indeed it has them) but only 3
// can be used for our purposes.
#define USABLE_LED_ELEMENTS 3

static IOHIDManagerRef _hid_manager = NULL;
static IOHIDDeviceRef _kb_device = NULL;
// IOHIDDeviceCopyMatchingElements return LED elements.

// for Kinesis, it ends up being, we have on the physical keyboard:
// 1. caps lock,
// 2. num lock
// 3. scroll lock
// however, when we get refs to the leds, they may not be in that order.
static IOHIDElementRef _leds[USABLE_LED_ELEMENTS];

static uint8_t _initialized = 0;

/* loggers */

#define LOG_CFSTRING(label, cfstr)                          \
    do                                                      \
    {                                                       \
        char _buf[256];                                     \
        if ((cfstr) &&                                      \
            CFStringGetCString((cfstr), _buf, sizeof(_buf), \
                               kCFStringEncodingUTF8))      \
            printf("%s: %s\n", (label), _buf);              \
        else                                                \
            printf("%s: <null>\n", (label));                \
    } while (0)

void log_device(IOHIDDeviceRef device_ref)
{
    CFStringRef transport = (CFStringRef)IOHIDDeviceGetProperty(device_ref, CFSTR(kIOHIDTransportKey));
    CFStringRef manufacturer = (CFStringRef)IOHIDDeviceGetProperty(device_ref, CFSTR(kIOHIDManufacturerKey));
    CFStringRef product = (CFStringRef)IOHIDDeviceGetProperty(device_ref, CFSTR(kIOHIDProductKey));

    // printf("IOHIDDevice: \n");
    LOG_CFSTRING("\ttransport", transport);
    LOG_CFSTRING("\tmanufacturer", manufacturer);
    LOG_CFSTRING("\tproduct", product);
    printf("\n");
}

void log_element(IOHIDElementRef element_ref)
{
    uint32_t usage_page = IOHIDElementGetUsagePage(element_ref);
    uint32_t usage = IOHIDElementGetUsage(element_ref);

    printf("\t IOHIDElement = (page: %d, usage: %d)\n", usage_page, usage);
}

/* setup */

static int
setup_hid_manager()
{
    _hid_manager = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
    if (NULL == _hid_manager)
    {
        printf("HIDManager reference failed\n");
        return 1;
    }

    if (CFGetTypeID(_hid_manager) == IOHIDManagerGetTypeID())
    {
        printf("HIDManager reference created\n");
    }

    return 0;
}

static int
setup_matching_criteria()
{
    // hierarchy is:
    // 1. GenericDesktop
    // 2. GD_Keyboard
    // 3. kHIDPage_LEDs

    CFStringRef keys[2];
    CFNumberRef values[2];

    keys[0] = CFSTR(kIOHIDDeviceUsagePageKey);
    keys[1] = CFSTR(kIOHIDDeviceUsageKey);

    int usage_page_key = kHIDPage_GenericDesktop;
    int usage_key = kHIDUsage_GD_Keyboard;

    values[0] = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &usage_page_key);
    values[1] = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &usage_key);

    // this will only match general desktop devices that are keyboards.
    // if we want to match on mice and keyboards, remove the `kHIDUsage_GD_Keyboard` key.
    CFDictionaryRef matching = CFDictionaryCreate(
        kCFAllocatorDefault,
        (const void **)keys,
        (const void **)values,
        2,
        &kCFCopyStringDictionaryKeyCallBacks,
        &kCFTypeDictionaryValueCallBacks);

    if (NULL == matching)
    {
        printf("HIDManager failed to set matching criteria\n.");
        return 1;
    }

    IOHIDManagerSetDeviceMatching(_hid_manager, matching);

    // don't release `CFSTR`
    CFRelease(values[0]);
    CFRelease(values[1]);
    CFRelease(matching);
    printf("HIDManager set matching criteria\n");
    return 0;
}

static int
hid_manager_open()
{
    IOReturn res = IOHIDManagerOpen(_hid_manager, kIOHIDOptionsTypeNone);
    if (kIOReturnSuccess != res)
    {
        printf("HIDManager failed to open\n");
        return 1;
    }
    printf("HIDManager opened\n");
    return 0;
}

/* tear down */

static int
hid_manager_close()
{
    IOReturn res = IOHIDManagerClose(_hid_manager, kIOHIDOptionsTypeNone);
    if (kIOReturnSuccess != res)
    {
        printf("HIDManager failed to close\n");
        return 1;
    }
    printf("HIDManager closed\n");
    return 0;
}

static void
hid_manager_destroy()
{
    if (NULL != _hid_manager)
    {
        CFRelease(_hid_manager);
        _hid_manager = NULL;
        printf("HIDManager reference released\n");
    }
}

/* device browsing */

static int
get_devices(IOHIDDeviceRef **devices_out, int *devices_count_out)
{
    // copy the devices from the manager
    CFSetRef device_set = IOHIDManagerCopyDevices(_hid_manager);
    if (NULL == device_set)
    {
        printf("failed to get devices\n");
        return 1;
    }
    CFIndex device_count = CFSetGetCount(device_set);
    IOHIDDeviceRef *devices = malloc(sizeof(IOHIDDeviceRef) * device_count);
    // get `IOHIDDeviceRefs` from the set
    CFSetGetValues(device_set, (const void **)devices);
    CFRelease(device_set);
    *devices_out = devices;
    *devices_count_out = (int)device_count;
    return 0;
}

static void
setup_keyboard()
{
    IOHIDDeviceRef *devices = NULL;
    int devices_count = 0;

    if (get_devices(&devices, &devices_count))
    {
        printf("failed to find keyboard\n");
        return;
    }

    for (int i = 0; i < devices_count; i++)
    {
        IOHIDDeviceRef current_device = devices[i];
        CFStringRef manufacturer = (CFStringRef)IOHIDDeviceGetProperty(current_device, CFSTR(kIOHIDManufacturerKey));
        if (NULL == manufacturer)
        {
            continue;
        }

        if (0 != CFStringCompare(manufacturer, CFSTR(EXPECTED_MANUFACTURER), 0))
        {
            printf("IOHIDDevice not matching %s, continuing\n", EXPECTED_MANUFACTURER);
            log_device(current_device);
            continue;
        }

        _kb_device = current_device;
        printf("IOHIDDevice matched %s, set _kb_device\n", EXPECTED_MANUFACTURER);
        log_device(current_device);
        break;
    }

    if (NULL == _kb_device)
    {
        printf("failed to find keyboard among devices\n");
    }
    free(devices);
}

static void
setup_leds()
{
    int usage_page_key = kHIDPage_LEDs;
    // setup the matching dictionary for LED Elements in the Generi
    // Desktop > Keyboards devices hierarchy.
    // we then want to make sure they get filtered.
    CFStringRef keys[] = {
        CFSTR(kIOHIDElementUsagePageKey)};
    CFNumberRef values[] = {
        CFNumberCreate(kCFAllocatorDefault,
                       kCFNumberIntType,
                       &(int){usage_page_key})};

    // this will match specific things on the device:
    // https://github.com/apple-oss-distributions/IOHIDFamily/blob/main/IOHIDFamily/IOHIDUsageTables.h
    CFDictionaryRef matching = CFDictionaryCreate(
        kCFAllocatorDefault,
        (const void **)keys,
        (const void **)values,
        1,
        &kCFCopyStringDictionaryKeyCallBacks,
        &kCFTypeDictionaryValueCallBacks);

    CFArrayRef elements = IOHIDDeviceCopyMatchingElements(_kb_device, matching, kIOHIDOptionsTypeNone);
    // don't release `keys[0]` becasue `CFSTR` isn't releasable.
    CFRelease(values[0]);
    CFRelease(matching);

    if (!elements)
    {
        printf("failed to find LED elements\n");
        return;
    }

    CFIndex count = CFArrayGetCount(elements);
    // again, it reports 4, but we only want the first 3.
    if (count < USABLE_LED_ELEMENTS)
    {
        printf("failed to find %d LEDs\n", USABLE_LED_ELEMENTS);
    }
    else
    {
        // we're going to copy the leds globally, so retain the `CFArrayRef`
        // entries and then free them up later.
        for (CFIndex i = 0; i < USABLE_LED_ELEMENTS; i++)
        {
            // like the comment says above: the physical order is fixed, but
            // the way we get them back doesn't necessarily correspond to the
            // physical LTR ordering.
            IOHIDElementRef led = (IOHIDElementRef)CFArrayGetValueAtIndex(elements, i);
            uint32_t usage = IOHIDElementGetUsage(led);
            uint8_t target_index = 0;
            // force ordering based on usage (i.e. what the key is for).
            switch (usage)
            {
            case kHIDUsage_LED_NumLock:
                target_index = 1;
                break;
            case kHIDUsage_LED_CapsLock:
                target_index = 0;
                break;
            case kHIDUsage_LED_ScrollLock:
                target_index = 2;
                break;
            default:
                continue;
            }
            _leds[target_index] = (IOHIDElementRef)CFRetain(led);
        }
    }

    CFRelease(elements);
}

static void
led_toggle_with_value(CFIndex led_index, uint8_t value)
{
    if (!_initialized)
    {
        printf("can't toggle LED when not initialized\n");
        return;
    }

    if (value > 1)
    {
        // they're binary (on/off), so value has to be 0/1.
        printf("invalid LED setting %d\n", value);
        return;
    }

    IOHIDElementRef led = _leds[led_index];
    if (NULL == led)
    {
        printf("invalid LED at index %ld\n", led_index);
        return;
    }

    IOHIDValueRef hid_value = IOHIDValueCreateWithIntegerValue(kCFAllocatorDefault, led, 0, value);
    if (NULL == hid_value)
    {
        printf("failed to toggle LED\n");
        return;
    }
    // set the value synchronously.
    IOHIDDeviceSetValue(_kb_device, led, hid_value);
    CFRelease(hid_value);
}

/* public api */

void hi_init()
{
    if (_initialized)
    {
        return;
    }

    if (setup_hid_manager())
    {
        return;
    }
    if (setup_matching_criteria())
    {
        return;
    }
    if (hid_manager_open())
    {
        return;
    }

    _initialized = 1;

    setup_keyboard();
    if (NULL == _kb_device)
    {
        return;
    }

    setup_leds();

    // clean slate - turn all leds off.
    for (CFIndex i = 0; i < USABLE_LED_ELEMENTS; i++)
    {
        led_toggle_with_value(i, 0);
    }
    usleep(5000);
}

void hi_destroy()
{
    // turn all LEDs off as clean up - must be done before freeing
    // the `_kb_device`.
    for (CFIndex i = 0; i < USABLE_LED_ELEMENTS; i++)
    {
        led_toggle_with_value(i, 0);
        IOHIDElementRef led = _leds[i];
        if (NULL == led)
        {
            continue;
        }
        CFRelease(led);
        _leds[i] = NULL;
        printf("_led_%ld reference released\n", i);
    }

    if (NULL != _kb_device)
    {
        // this reference isn't owned by us afaict.
        // releasing causes a double free.
        printf("_kb_device nulled\n");
        _kb_device = NULL;
    }

    if (hid_manager_close())
    {
        return;
    }
    hid_manager_destroy();
    _initialized = 0;
}

void hi_set_led(uint8_t led_index, uint8_t setting)
{
    led_toggle_with_value(led_index, setting);
}