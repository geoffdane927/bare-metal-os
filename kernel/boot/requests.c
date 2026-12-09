#include "kernel.h"
__attribute__((used,section(".limine_requests_start"))) static volatile uint64_t requests_start[4]=LIMINE_REQUESTS_START_MARKER;
__attribute__((used,section(".limine_requests"))) volatile uint64_t limine_base_revision[3]=LIMINE_BASE_REVISION(3);
__attribute__((used,section(".limine_requests"))) volatile struct limine_memmap_request memmap_request={.id=LIMINE_MEMMAP_REQUEST_ID,.revision=0};
__attribute__((used,section(".limine_requests"))) volatile struct limine_hhdm_request hhdm_request={.id=LIMINE_HHDM_REQUEST_ID,.revision=0};
__attribute__((used,section(".limine_requests"))) volatile struct limine_framebuffer_request framebuffer_request={.id=LIMINE_FRAMEBUFFER_REQUEST_ID,.revision=0};
__attribute__((used,section(".limine_requests_end"))) static volatile uint64_t requests_end[2]=LIMINE_REQUESTS_END_MARKER;
bool boot_protocol_supported(void){return LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision);}
struct limine_memmap_response *boot_memmap(void){return memmap_request.response;}
uint64_t boot_hhdm(void){return hhdm_request.response?hhdm_request.response->offset:0;}
struct limine_framebuffer *boot_framebuffer(void){return framebuffer_request.response&&framebuffer_request.response->framebuffer_count?framebuffer_request.response->framebuffers[0]:0;}
