/* Generated identity shared by all POST renderers; never manually label a kernel. */
#ifndef FRF_PI4_POST_VERSIONS_H
#define FRF_PI4_POST_VERSIONS_H
#if defined(AGA_PISTORM)
#include "frf_build_id_generated.h"
#else
#define FRF_POST_PI4_VERSION "NON-AGA"
#define FRF_POST_AGA_VERSION "NONE"
#define FRF_POST_GIT "N/A"
#define FRF_POST_DATE __DATE__
#endif
#define FRF_POST_FRF_LABEL "FRF PI4 " FRF_POST_PI4_VERSION " GIT " FRF_POST_GIT
#define FRF_POST_AGA_LABEL FRF_POST_AGA_VERSION
#if defined(FRF_PI4_RDB_WRITE_EXPERIMENTAL) && defined(FRF_PI4_USB_MASS_RW)
#define FRF_POST_USB_LABEL "PI4 ARM USB / RDB RW"
#elif defined(FRF_PI4_USB_MASS_RO)
#define FRF_POST_USB_LABEL "PI4 ARM USB / MSC RO"
#else
#define FRF_POST_USB_LABEL "PI4 ARM USB"
#endif
#endif
