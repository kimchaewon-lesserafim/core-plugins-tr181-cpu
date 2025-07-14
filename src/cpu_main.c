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

#include "tr181-cpu.h"

#define ME "cpu_mn"

typedef struct {
    amxd_dm_t* dm;
    amxo_parser_t* parser;
} app_t;

static app_t app;

amxd_dm_t* get_dm(void) {
    SAH_TRACEZ_IN(ME);
    return app.dm;
    SAH_TRACEZ_OUT(ME);
}

amxd_object_t* get_object(const char* path) {
    SAH_TRACEZ_IN(ME);
    amxd_object_t* object = NULL;

    when_str_empty(path, exit);
    object = amxd_dm_findf(get_dm(), "%s", path);
exit:
    SAH_TRACEZ_OUT(ME);
    return object;
}

static int init(amxd_dm_t* dm, amxo_parser_t* parser) {
    SAH_TRACEZ_IN(ME);
    app.dm = dm;
    app.parser = parser;
    SAH_TRACEZ_OUT(ME);
    return 0;
}

void _cpu_app_start(UNUSED const char* const sig_name,
                    UNUSED const amxc_var_t* const data,
                    UNUSED void* const priv) {
    SAH_TRACEZ_INFO(ME, "TR181-cpu plugin starting");
    cpu_init_all();
}

const char* extract_cpu_name(const char* alias, amxc_string_t* alias_str) {
    SAH_TRACEZ_IN(ME);
    const char* cpu_name = NULL;
    int offset = 0;

    when_str_empty(alias, exit);
    when_true(amxc_string_setf(alias_str, "%s", alias), exit);
    offset = amxc_string_search(alias_str, "cpu", 0);
    when_true(offset == -1, exit);
    cpu_name = amxc_string_get(alias_str, offset);

exit:
    SAH_TRACEZ_OUT(ME);
    return cpu_name;
}

int build_cpufreq_path(const char* cpu_name, const char* filename, amxc_string_t* sysfs_path) {
    SAH_TRACEZ_IN(ME);
    int retval = -1;

    when_str_empty(cpu_name, exit);
    when_str_empty(filename, exit);
    retval = amxc_string_setf(sysfs_path, CPU_DVFS_PATH_FMT "%s", cpu_name, filename);

exit:
    SAH_TRACEZ_OUT(ME);
    return retval;
}

static int cpu_scaling_is_supported(const char* cpu_name) {
    SAH_TRACEZ_IN(ME);
    amxc_string_t avail_govs_path;
    int retval = -1;

    amxc_string_init(&avail_govs_path, 0);
    build_cpufreq_path(cpu_name, "scaling_available_governors", &avail_govs_path);
    retval = access(amxc_string_get(&avail_govs_path, 0), R_OK);
    if(retval == 0) {
        SAH_TRACEZ_INFO(ME, "file %s exit!", cpu_name);
    }
    amxc_string_clean(&avail_govs_path);
    SAH_TRACEZ_OUT(ME);
    return retval;
}

int cpu_init_all(void) {
    SAH_TRACEZ_IN(ME);
    int retval = 0;
    amxd_object_t* dvfs_obj = NULL;
    amxc_string_t alias_str;

    amxc_var_t cpu_params;
    amxc_string_init(&alias_str, 0);

    SAH_TRACEZ_INFO(ME, "Initializing DVFS object!");

    amxc_var_init(&cpu_params);
    amxd_object_for_each(instance, it, get_object(CPUS_CPU_TR181_PATH)) {
        amxd_object_get_params(amxc_llist_it_get_data(it, amxd_object_t, it), &cpu_params, amxd_dm_access_protected);
        amxc_var_log(&cpu_params);
        const char* cpu_name = extract_cpu_name(GET_CHAR(&cpu_params, "Alias"), &alias_str);
        dvfs_obj = amxd_object_get(amxc_llist_it_get_data(it, amxd_object_t, it), "DVFS");
        when_null_status(dvfs_obj, exit, retval = -1);
        retval |= cpu_init(dvfs_obj, cpu_name);
    }

exit:
    amxc_var_clean(&cpu_params);
    amxc_string_clean(&alias_str);
    SAH_TRACEZ_OUT(ME);
    return retval;
}

amxd_status_t update_dvfs_info(amxd_object_t* dvfs_obj, const char* cpu_name) {
    SAH_TRACEZ_IN(ME);
    amxd_status_t retval = amxd_status_unknown_error;
    dvfs_info_t* dvfs_info = calloc(1, sizeof(dvfs_info_t));

    dvfs_info->current_frequency = read_frequency(cpu_name, "scaling_cur_freq");
    dvfs_info->min_frequency = read_frequency(cpu_name, "cpuinfo_min_freq");
    dvfs_info->max_frequency = read_frequency(cpu_name, "cpuinfo_max_freq");
    dvfs_info->scaling_available_governors = read_scaling_governors(cpu_name, "scaling_available_governors");
    dvfs_info->scaling_available_frequencies = read_scaling_frequencies(cpu_name, "scaling_available_frequencies");

    retval = update_dvfs_dm(dvfs_obj, dvfs_info);
    free(dvfs_info->scaling_available_frequencies);
    free(dvfs_info->scaling_available_governors);
    free(dvfs_info);
    SAH_TRACEZ_OUT(ME);

    return retval;
}

amxd_status_t cpu_init(amxd_object_t* dvfs_obj, const char* cpu_name) {
    SAH_TRACEZ_IN(ME);
    amxd_status_t retval = amxd_status_unknown_error;
    bool enable = false;
    bool supported = false;
    amxc_var_t cpu_params;

    amxc_var_init(&cpu_params);
    if(cpu_scaling_is_supported(cpu_name) == 0) {
        retval = set_supported(dvfs_obj, true);
    } else {
        retval = set_supported(dvfs_obj, false);
    }
    retval = amxd_object_get_params(dvfs_obj, &cpu_params, amxd_dm_access_protected);
    amxc_var_log(&cpu_params);

    when_failed_trace(retval, exit, ERROR, "Could not read parameters from cpu object");
    enable = GET_BOOL(&cpu_params, "Enable");
    supported = GET_BOOL(&cpu_params, "Supported");

    if(!supported) {
        set_status(dvfs_obj, "Unsupported");
        goto exit;
    } else {
        if(enable) {
            set_status(dvfs_obj, "Enabled");
        } else {
            set_status(dvfs_obj, "Disabled");
        }
    }
    update_dvfs_info(dvfs_obj, cpu_name);

exit:
    amxc_var_clean(&cpu_params);
    SAH_TRACEZ_OUT(ME);
    return retval;
}

amxd_status_t update_dvfs_dm(amxd_object_t* object, dvfs_info_t* dvfs_info) {
    SAH_TRACEZ_IN(ME);
    amxd_status_t retval = amxd_status_unknown_error;
    amxd_trans_t trans;

    amxd_trans_init(&trans);
    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
    amxd_trans_select_object(&trans, object);

    amxd_trans_set_value(uint64_t, &trans, "CurrentFrequency", dvfs_info->current_frequency);
    amxd_trans_set_value(uint64_t, &trans, "MinFrequency", dvfs_info->min_frequency);
    amxd_trans_set_value(uint64_t, &trans, "MaxFrequency", dvfs_info->max_frequency);
    amxd_trans_set_value(csv_string_t, &trans, "ScalingAvailableGovernors", dvfs_info->scaling_available_governors);
    amxd_trans_set_value(csv_string_t, &trans, "ScalingAvailableFrequencies", dvfs_info->scaling_available_frequencies);

    retval = amxd_trans_apply(&trans, get_dm());
    if(retval != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to apply transaction with error code %d", retval);
    }

    amxd_trans_clean(&trans);
    SAH_TRACEZ_OUT(ME);
    return retval;
}

amxd_status_t set_supported(amxd_object_t* object, bool supported) {
    SAH_TRACEZ_IN(ME);
    amxd_status_t retval = amxd_status_unknown_error;
    amxd_trans_t trans;

    amxd_trans_init(&trans);
    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
    amxd_trans_select_object(&trans, object);

    amxd_trans_set_value(bool, &trans, "Supported", supported);
    retval = amxd_trans_apply(&trans, get_dm());
    if(retval != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to apply transaction with error code %d", retval);
    }

    amxd_trans_clean(&trans);
    SAH_TRACEZ_OUT(ME);
    return retval;
}

amxd_status_t set_status(amxd_object_t* object, const char* new_status) {
    SAH_TRACEZ_IN(ME);
    amxd_status_t retval = amxd_status_unknown_error;
    amxd_trans_t trans;

    amxd_trans_init(&trans);
    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
    amxd_trans_select_object(&trans, object);

    amxd_trans_set_value(cstring_t, &trans, "Status", new_status);

    retval = amxd_trans_apply(&trans, get_dm());
    if(retval != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to apply transaction with error code %d", retval);
    }

    amxd_trans_clean(&trans);
    SAH_TRACEZ_OUT(ME);
    return retval;
}

u_int64_t read_frequency(const char* cpu_name, const char* filename) {
    SAH_TRACEZ_IN(ME);
    amxc_string_t freq_path;
    FILE* freq_file = NULL;
    u_int64_t scaling_freq = 0;
    int matched_val = 0;

    amxc_string_init(&freq_path, 0);
    build_cpufreq_path(cpu_name, filename, &freq_path);
    freq_file = fopen(amxc_string_get(&freq_path, 0), "r");
    if(freq_file == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed to open scaling_freq file of %s. Err message: %s", amxc_string_get(&freq_path, 0), strerror(errno));
        goto exit;
    }

    matched_val = fscanf(freq_file, "%lu", &scaling_freq);

    if(matched_val < 1) {
        SAH_TRACEZ_INFO(ME, "No freq value could be read");
    }
    fclose(freq_file);

exit:
    SAH_TRACEZ_OUT(ME);
    amxc_string_clean(&freq_path);
    return scaling_freq;
}

cstring_t read_scaling_governor(const char* cpu_name, const char* filename) {
    SAH_TRACEZ_IN(ME);
    cstring_t scaling_governor = malloc(128);
    amxc_string_t scaling_governor_path;
    FILE* scaling_governor_file = NULL;
    int matched_val = 0;

    amxc_string_init(&scaling_governor_path, 0);
    build_cpufreq_path(cpu_name, filename, &scaling_governor_path);
    scaling_governor_file = fopen(amxc_string_get(&scaling_governor_path, 0), "r");
    if(scaling_governor_file == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed to open scaling_freq file of %s. Err message: %s", amxc_string_get(&scaling_governor_path, 0), strerror(errno));
        goto exit;
    }

    matched_val = fscanf(scaling_governor_file, "%s", scaling_governor);

    if(matched_val < 1) {
        SAH_TRACEZ_INFO(ME, "No scaling governor value could be read");
    }
    fclose(scaling_governor_file);

exit:
    SAH_TRACEZ_OUT(ME);
    amxc_string_clean(&scaling_governor_path);
    return scaling_governor;
}

csv_string_t read_scaling_governors(const char* cpu_name, const char* filename) {
    amxc_string_t scaling_governors_path;
    csv_string_t value_str = NULL;

    amxc_var_t scaling_governors_csv;
    amxc_var_init(&scaling_governors_csv);
    amxc_var_set_type(&scaling_governors_csv, AMXC_VAR_ID_LIST);
    amxc_string_init(&scaling_governors_path, 0);

    build_cpufreq_path(cpu_name, filename, &scaling_governors_path);
    FILE* file = fopen(amxc_string_get(&scaling_governors_path, 0), "r");
    if(file == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed to open scaling_governors file of %s. Err message: %s", amxc_string_get(&scaling_governors_path, 0), strerror(errno));
        goto exit;
    }

    char line[MAX_LINE_LEN] = {0};
    if(!fgets(line, sizeof(line), file)) {
        fclose(file);
        goto exit;
    }
    fclose(file);
    char* token = strtok(line, " \n");
    while(token != NULL) {
        const char* current_token = token;
        size_t token_len = strlen(current_token);
        char* copy = (char*) malloc(token_len + 1);
        strcpy(copy, current_token);
        amxc_var_add(cstring_t, &scaling_governors_csv, copy);
        token = strtok(NULL, " \n");
    }
    value_str = amxc_var_dyncast(csv_string_t, &scaling_governors_csv);

exit:
    amxc_string_clean(&scaling_governors_path);
    amxc_var_clean(&scaling_governors_csv);
    return value_str;
}

csv_string_t read_scaling_frequencies(const char* cpu_name, const char* filename) {
    amxc_string_t scaling_frequencies_path;
    csv_string_t value_str = NULL;

    amxc_var_t scaling_frequencies_csv;
    amxc_var_init(&scaling_frequencies_csv);
    amxc_var_set_type(&scaling_frequencies_csv, AMXC_VAR_ID_LIST);
    amxc_string_init(&scaling_frequencies_path, 0);

    build_cpufreq_path(cpu_name, filename, &scaling_frequencies_path);
    FILE* file = fopen(amxc_string_get(&scaling_frequencies_path, 0), "r");

    if(file == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed to open scaling_frequencies file of %s. Err message: %s", amxc_string_get(&scaling_frequencies_path, 0), strerror(errno));
        goto exit;
    }
    char line[MAX_LINE_LEN] = {0};
    if(!fgets(line, sizeof(line), file)) {
        fclose(file);
        goto exit;
    }

    fclose(file);
    char* token = strtok(line, " \n");
    while(token != NULL) {
        const char* current_token = token;
        char* endptr = NULL;
        uint64_t value = strtoull(current_token, &endptr, 10);
        if((endptr == current_token) || (*endptr != '\0')) {
            SAH_TRACEZ_NOTICE(ME, "Invalid frequency token: '%s'", current_token);
            goto exit;
        }
        amxc_var_add(uint64_t, &scaling_frequencies_csv, value);
        token = strtok(NULL, " \n");
    }
    value_str = amxc_var_dyncast(csv_string_t, &scaling_frequencies_csv);

exit:
    amxc_string_clean(&scaling_frequencies_path);
    amxc_var_clean(&scaling_frequencies_csv);
    return value_str;
}

int _cpu_main(int reason, amxd_dm_t* dm, amxo_parser_t* parser) {
    SAH_TRACEZ_IN(ME);
    int retval = 0;

    switch(reason) {
    case AMXO_START:
        SAH_TRACEZ_NOTICE(ME, "Starting tr181-cpu plugin");
        retval = init(dm, parser);
        break;
    case AMXO_STOP:
        SAH_TRACEZ_NOTICE(ME, "Stopping tr181-cpu plugin");
        app.dm = NULL;
        app.parser = NULL;
        break;
    }
    SAH_TRACEZ_OUT(ME);
    return retval;
}
