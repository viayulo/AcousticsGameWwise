// Copyright (c) 2013 http://www.microsoft.com. All rights reserved.
//
// Declares the query debug information class
// Nikunjr, 7/25/2013

#pragma once

#include "MemoryOverrides.h"
#include "ProbeInterp.h"
#include "ReceiverInterpolationWeights.h"

namespace TritonRuntime
{
    class QueryDebugInfo
    {
        friend class EncodedProbeData;
        friend class SpatialProbeDistribution;
        friend class EncodedMapData;
        friend class DebugInfoWeightSetter;

        TRITON_PREVENT_HEAP_ALLOCATION;

    public:
        static const int MaxMessages = 16;

        enum MessageType
        {
            NoError,
            Warning,
            Error,
            Fatal
        };

        struct DebugMessage
        {
            TRITON_PREVENT_HEAP_ALLOCATION;

        public:
            static const int MaxMessageLength = 128;

            MessageType Type;
            wchar_t MessageString[MaxMessageLength];

            inline void ResetType()
            {
                Type = NoError;
            }
        };

    private:
        DebugMessage _Messages[MaxMessages];
        int _MessageCount;
        bool _DidQuerySucceed;

        ProbeInterpVals _ProbeWeights[MaxInterpProbes];
        ReceiverInterpolationWeights _ReceiverWeights[MaxInterpProbes];

        bool _PushMessage(MessageType type, const wchar_t* Message);
        void _Reset();

        void _SetProbeWeights(const ProbeInterpVals* vals);
        void _SetReceiverWeights(int ProbeIndex, const ReceiverInterpolationWeights& ReceiverWeights);

    public:
        QueryDebugInfo();
        ~QueryDebugInfo();

        int CountMessagesOfType(MessageType type) const;

        void GetProbeInterpWeights(ProbeInterpVals OutWeights[MaxInterpProbes]) const;
        ReceiverInterpolationWeights GetReceiverInterpWeightsForProbe(int ProbeIndex) const;
        int GetMessageCount() const;
        bool DidQuerySucceed() const;
        const DebugMessage* GetMessageList(int& OutNumMessages) const;
    };
} // namespace TritonRuntime