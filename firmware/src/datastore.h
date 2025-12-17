#ifndef _DATASTORE_H
#define _DATASTORE_H

#include <Arduino.h>
#include <functional>
#include <time.h>

namespace datastore {

extern size_t next_slot_offset;

void setup ();
void register_httpd_handlers ();
void loop (time_t now);

// if consumer == 0, returns the size of the data
// otherwise, returns errors from consumer
int extract (time_t start, time_t end,
             std::function<int(const void *, size_t)> consume);

} // namespace
#endif // _DATASTORE_H
