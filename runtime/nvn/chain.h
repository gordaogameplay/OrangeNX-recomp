#pragma once
/* CHAIN instrumentation: LARECOMP_CHAIN=1 -> "CHAIN <stage> ..." on stderr. Verify Maxwell->SPIR-V->Vulkan->G610->HDMI. */
#include <stdio.h>
#include <stdlib.h>
extern int g_chain;
#define CHAIN(...) do { if (g_chain) { fprintf(stderr, "CHAIN "); fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)
