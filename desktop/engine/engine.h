#pragma once
#ifdef _WIN32
#define TGS_EXPORT __declspec(dllexport)
#else
#define TGS_EXPORT __attribute__((visibility("default")))
#endif
extern "C" {
TGS_EXPORT const char *sweep_request(const char *request);
TGS_EXPORT void sweep_free(const char *response);
}
