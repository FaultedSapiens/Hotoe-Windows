#include "capabilities.h"

const Capability gCapabilities[] =
{
    // Canonical Hotoe v1.1 wire actions
    { L"readFile",                     RequestFileContent       },
    { L"writeFile",                    WriteFileCapability      },
    { L"removeFile",                   RemoveFileCapability     },
    { L"scanDirectory",                ScanDirectory            },
    { L"execute",                      ExecuteCommand           },
    { L"killDaemon",                   KillDaemonCapability     },
    { L"getDaemons",                   GetDaemonsCapability     },
    { L"getValueFromCache",            GetValueFromCache        },
    { L"getKeyValues",                 GetKeyValues             },
    { L"deleteFromCache",              DeleteFromCache          },
    { L"registerHotkey",               RegisterHotkeyCapability },

    // Direct / non-promise wire forms
    { L"RIR",                          RecalculateInputRegions  },
    { L"CLOSE",                        Close                    },
    { L"BROWSE",                       OpenExternalCapability   },
    { L"STORE",                        SaveToCache              }
};

const size_t gCapabilityCount =
    sizeof(gCapabilities) /
    sizeof(gCapabilities[0]);
