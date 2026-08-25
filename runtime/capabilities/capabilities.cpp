#include "capabilities.h"

const Capability gCapabilities[] =
{
    { L"fx.ping",                      Ping                     },
    { L"fx.version",                   Version                  },
    { L"fx.close",                     Close                    },

    { L"fx.closeApplication",          Close                    },
    { L"fx.recalculateInputRegions",   RecalculateInputRegions  },
    { L"fx.pushString",                PushString               },

    { L"fx.requestFileContent",        RequestFileContent       },
    { L"fx.writeFile",                 WriteFileCapability      },
    { L"fx.removeFile",                RemoveFileCapability     },
    { L"fx.scanDirectory",             ScanDirectory            },

    { L"fx.saveToCache",               SaveToCache              },
    { L"fx.getValueFromCache",         GetValueFromCache        },
    { L"fx.getKeyValues",              GetKeyValues             },
    { L"fx.deleteFromCache",           DeleteFromCache          },

    { L"fx.execute",                   ExecuteCommand           },
    { L"fx.getDaemons",                GetDaemonsCapability     },
    { L"fx.killDaemon",                KillDaemonCapability     },

    { L"fx.openExternal",              OpenExternalCapability   },
    { L"fx.registerHotkey",            RegisterHotkeyCapability },
    { L"fx.localBusAddress",           LocalBusAddressCapability}
};

const size_t gCapabilityCount =
    sizeof(gCapabilities) /
    sizeof(gCapabilities[0]);
