#include "dispatcher.h"

#include "capabilities/capabilities.h"

const Capability* FindCapability(
    const std::wstring& name
)
{
    for(size_t i=0;i<gCapabilityCount;i++)
    {
        if(name==gCapabilities[i].name)
            return &gCapabilities[i];
    }

    return nullptr;
}

RuntimeResponse InvokeCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    const Capability* capability =
        FindCapability(
            request.capability
        );

    if(!capability)
    {
        RuntimeResponse response{};
        response.id = request.id;
        response.callId = request.callId;
        response.ok = false;
        response.result = L"";
        response.error = L"Unknown capability";
        return response;
    }

    RuntimeResponse response =
        capability->function(
            runtime,
            request
        );

    if (response.callId.empty())
    {
        response.callId = request.callId;
    }

    return response;
}