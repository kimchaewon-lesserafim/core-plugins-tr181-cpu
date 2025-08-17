/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2024 SoftAtHome
**
** Redistribution and use in source and binary forms, with or without modification,
** are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
** this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
** this list of conditions and the following disclaimer in the documentation
** and/or other materials provided with the distribution.
**
** Subject to the terms and conditions of this license, each copyright holder
** and contributor hereby grants to those receiving rights under this license
** a perpetual, worldwide, non-exclusive, no-charge, royalty-free, irrevocable
** (except for failure to satisfy the conditions of this license) patent license
** to make, have made, use, offer to sell, sell, import, and otherwise transfer
** this software, where such license applies only to those patent claims, already
** acquired or hereafter acquired, licensable by such copyright holder or contributor
** that are necessarily infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright holders and
** non-copyrightable additions of contributors, in source or binary form) alone;
** or
**
** (b) combination of their Contribution(s) with the work of authorship to which
** such Contribution(s) was added by such copyright holder or contributor, if,
** at the time the Contribution is added, such addition causes such combination
** to be necessarily infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any copyright
** holder or contributor is granted under this license, whether expressly, by
** implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
** DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
** SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
** CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
** OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
** USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

#if !defined(__TR181_CPU_H__)
#define __TR181_CPU_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <string.h>
#include <errno.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_action.h>
#include <amxd/amxd_transaction.h>
#include <amxo/amxo.h>

#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#define CPU_DVFS_PATH_FMT "/sys/devices/system/cpu/%s/cpufreq/"
#define CPUS_CPU_TR181_PATH "CPUs.CPU."
#define DEFAULT_CPU_NAME "cpu0"

#define MAX_LINE_LEN 1024

typedef struct {
    u_int64_t current_frequency;
    u_int64_t min_frequency;
    u_int64_t max_frequency;
    csv_string_t scaling_available_frequencies;
    csv_string_t scaling_available_governors;
} dvfs_info_t;


// Entry point
int _cpu_main(int reason, amxd_dm_t* dm, amxo_parser_t* parser);

// Event handlers
void _cpu_app_start(const char* const sig_name, const amxc_var_t* const data, void* const priv);

int cpu_init_all(void);
amxd_status_t cpu_init(amxd_object_t* dvfs_obj, const char* cpu_name);
amxd_status_t update_dvfs_info(amxd_object_t* dvfs_obj, const char* cpu_name);
amxd_dm_t* get_dm(void);
amxd_object_t* get_object(const char* path);
int build_cpufreq_path(const char* cpu_name, const char* filename, amxc_string_t* sysfs_path);
const char* extract_cpu_name(const char* alias, amxc_string_t* alias_str);
amxd_status_t set_supported(amxd_object_t* object, bool supported);
amxd_status_t set_status(amxd_object_t* object, const char* new_status);
amxd_status_t update_dvfs_dm(amxd_object_t* object, dvfs_info_t* dvfs_info);
u_int64_t read_frequency(const char* cpu_name, const char* filename);
csv_string_t read_scaling_governors(const char* cpu_name, const char* filename);
csv_string_t read_scaling_frequencies(const char* cpu_name, const char* filename);
cstring_t read_scaling_governor(const char* cpu_name, const char* filename);

#ifdef __cplusplus
}
#endif

#endif // __TR181_CPU_H__
