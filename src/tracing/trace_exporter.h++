
#ifndef CONCAL_TRACE_EXPORTER_H
#define CONCAL_TRACE_EXPORTER_H
#include "tracing/trace_event.h++"
#include <spdlog/spdlog.h>
#include <span>

class PerfettoTraceExporter {
public:

    void exportTrace(
        const std::span<const TraceEvent>& events,
        std::ostream& output);

};


#endif //CONCAL_TRACE_EXPORTER_H
