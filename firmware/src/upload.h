#ifndef _UPLOAD_H
#define _UPLOAD_H

namespace upload {

void setup ();
void register_httpd_handlers ();
void loop (time_t now);

} // namespace
#endif // _UPLOAD_H
