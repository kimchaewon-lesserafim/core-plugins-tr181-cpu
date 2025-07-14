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

#include "dm_tr181-cpu.h"
#include "tr181-cpu.h"

#define ME "cpu_start"



amxd_status_t _dvfs_enable_updated(UNUSED const char* const sig_name,
                                   const amxc_var_t* const data,
                                   UNUSED void* const priv) {
    SAH_TRACEZ_IN(ME);
    amxd_status_t status = amxd_status_unknown_error;
    amxc_var_t dvfs_params;

    amxc_var_init(&dvfs_params);
    amxd_object_t* dvfs_object = amxd_dm_signal_get_object(get_dm(), data);
    when_null_trace(dvfs_object, exit, ERROR, "DVFS object could not be found");
    status = amxd_object_get_params(dvfs_object, &dvfs_params, amxd_dm_access_protected);
    when_failed_trace(status, exit, ERROR, "Could not read parameters from DVFS object");

    if(!GET_BOOL(&dvfs_params, "Supported")) {
        status = set_status(dvfs_object, "Unsupported");
    } else {
        if(GET_BOOL(&dvfs_params, "Enable")) {
            status = set_status(dvfs_object, "Enabled");
        } else {
            status = set_status(dvfs_object, "Disabled");
        }
    }

exit:
    amxc_var_clean(&dvfs_params);
    SAH_TRACEZ_OUT(ME);
    return status;
}

static int set_scaling_max_freq(const char* cpu_name, uint32_t freq) {
    int retval = -1;
    amxc_string_t scaling_max_freq_path;

    amxc_string_init(&scaling_max_freq_path, 0);
    build_cpufreq_path(cpu_name, "scaling_max_freq", &scaling_max_freq_path);
    FILE* fp = fopen(amxc_string_get(&scaling_max_freq_path, 0), "w");
    if(fp == NULL) {
        SAH_TRACEZ_ERROR(ME, "Error opening file %s: %s", amxc_string_get(&scaling_max_freq_path, 0), strerror(errno));
        goto exit;
    }

    if(fprintf(fp, "%u\n", freq) < 0) {
        SAH_TRACEZ_ERROR(ME, "Error writing to file: %s", strerror(errno));
        fclose(fp);
        goto exit;
    }
    retval = 0;
    fflush(fp);
    fclose(fp);

exit:
    amxc_string_clean(&scaling_max_freq_path);
    return retval;
}

static int set_scaling_min_freq(const char* cpu_name, uint32_t freq) {
    int retval = -1;
    amxc_string_t scaling_min_freq_path;

    amxc_string_init(&scaling_min_freq_path, 0);
    build_cpufreq_path(cpu_name, "scaling_min_freq", &scaling_min_freq_path);
    FILE* fp = fopen(amxc_string_get(&scaling_min_freq_path, 0), "w");
    if(fp == NULL) {
        SAH_TRACEZ_ERROR(ME, "Error opening file %s: %s", amxc_string_get(&scaling_min_freq_path, 0), strerror(errno));
        goto exit;
    }

    if(fprintf(fp, "%u\n", freq) < 0) {
        SAH_TRACEZ_ERROR(ME, "Error writing to file: %s", strerror(errno));
        fclose(fp);
        goto exit;
    }
    retval = 0;
    fflush(fp);
    fclose(fp);

exit:
    amxc_string_clean(&scaling_min_freq_path);
    return retval;
}

static int set_scaling_governor(const char* cpu_name, const char* scaling_governor) {
    int retval = -1;
    amxc_string_t scaling_governor_path;

    amxc_string_init(&scaling_governor_path, 0);
    build_cpufreq_path(cpu_name, "scaling_governor", &scaling_governor_path);
    if(scaling_governor == NULL) {
        goto exit;
    }

    FILE* fp = fopen(amxc_string_get(&scaling_governor_path, 0), "w");
    if(fp == NULL) {
        SAH_TRACEZ_ERROR(ME, "Error opening file %s: %s", amxc_string_get(&scaling_governor_path, 0), strerror(errno));
        goto exit;
    }

    if(fprintf(fp, "%s\n", scaling_governor) < 0) {
        SAH_TRACEZ_ERROR(ME, "Error writing to file: %s", strerror(errno));
        fclose(fp);
        goto exit;
    }
    retval = 0;
    fflush(fp);
    fclose(fp);

exit:
    amxc_string_clean(&scaling_governor_path);
    return retval;
}

amxd_status_t _dvfs_scaling_max_frequency_updated(amxd_object_t* object,
                                                  amxd_param_t* param,
                                                  amxd_action_t reason,
                                                  amxc_var_t* const args,
                                                  amxc_var_t* const retval,
                                                  void* priv) {

    amxd_status_t status = amxd_status_unknown_error;
    amxd_object_t* cpu_obj = NULL;
    int rv = -1;
    bool enable = false;
    u_int64_t old_scaling_max_frequency = 0;
    uint64_t scaling_max_frequency = 0;
    amxc_var_t dvfs_params;
    amxc_var_t cpu_params;
    amxc_string_t alias_str;

    amxc_string_init(&alias_str, 0);
    amxc_var_init(&dvfs_params);
    amxc_var_init(&cpu_params);

    when_true_status(reason != action_param_write, exit, status = amxd_status_function_not_implemented);
    scaling_max_frequency = GET_UINT64(args, NULL);
    amxd_object_get_params(object, &dvfs_params, amxd_dm_access_protected);
    enable = GET_BOOL(&dvfs_params, "Enable");
    old_scaling_max_frequency = GET_UINT64(&dvfs_params, "ScalingMaxFrequency");
    cpu_obj = amxd_object_get_parent(object);
    when_null_trace(cpu_obj, exit, ERROR, "CPU object could not be found");
    status = amxd_object_get_params(cpu_obj, &cpu_params, amxd_dm_access_protected);
    when_failed_trace(status, exit, ERROR, "Could not read parameters from CPU object");
    const char* cpu_name = extract_cpu_name(GET_CHAR(&cpu_params, "Alias"), &alias_str);
    if(enable) {
        rv = set_scaling_max_freq(cpu_name, scaling_max_frequency);
        when_failed_trace(rv, exit, ERROR, "Failed to write to the scaling_max_freq file.");
    } else {
        amxc_var_set_uint64_t(args, old_scaling_max_frequency);
    }
    status = amxd_action_param_write(object, param, reason, args, retval, priv);

exit:
    amxc_var_clean(&cpu_params);
    amxc_var_clean(&dvfs_params);
    amxc_string_clean(&alias_str);
    SAH_TRACEZ_OUT(ME);
    return status;
}

amxd_status_t _dvfs_scaling_min_frequency_updated(amxd_object_t* object,
                                                  amxd_param_t* param,
                                                  amxd_action_t reason,
                                                  amxc_var_t* const args,
                                                  amxc_var_t* const retval,
                                                  void* priv) {

    amxd_status_t status = amxd_status_unknown_error;
    amxd_object_t* cpu_obj = NULL;
    int rv = -1;
    bool enable = false;
    uint64_t scaling_min_frequency = 0;
    u_int64_t old_scaling_min_frequency = 0;
    amxc_var_t dvfs_params;
    amxc_var_t cpu_params;
    amxc_string_t alias_str;

    amxc_string_init(&alias_str, 0);
    amxc_var_init(&dvfs_params);
    amxc_var_init(&cpu_params);

    when_true_status(reason != action_param_write, exit, status = amxd_status_function_not_implemented);
    scaling_min_frequency = GET_UINT64(args, NULL);
    amxd_object_get_params(object, &dvfs_params, amxd_dm_access_protected);
    enable = GET_BOOL(&dvfs_params, "Enable");
    old_scaling_min_frequency = GET_UINT64(&dvfs_params, "ScalingMinFrequency");
    cpu_obj = amxd_object_get_parent(object);
    when_null_trace(cpu_obj, exit, ERROR, "CPU object could not be found");
    status = amxd_object_get_params(cpu_obj, &cpu_params, amxd_dm_access_protected);
    when_failed_trace(status, exit, ERROR, "Could not read parameters from CPU object");
    const char* cpu_name = extract_cpu_name(GET_CHAR(&cpu_params, "Alias"), &alias_str);
    if(enable) {
        rv = set_scaling_min_freq(cpu_name, scaling_min_frequency);
        when_failed_trace(rv, exit, ERROR, "Failed to write to the scaling_min_freq file.");
    } else {
        amxc_var_set_uint64_t(args, old_scaling_min_frequency);
    }
    status = amxd_action_param_write(object, param, reason, args, retval, priv);

exit:
    amxc_var_clean(&cpu_params);
    amxc_var_clean(&dvfs_params);
    amxc_string_clean(&alias_str);
    SAH_TRACEZ_OUT(ME);
    return status;
}

amxd_status_t _dvfs_scaling_governor_updated(amxd_object_t* object,
                                             amxd_param_t* param,
                                             amxd_action_t reason,
                                             amxc_var_t* const args,
                                             amxc_var_t* const retval,
                                             void* priv) {

    amxd_status_t status = amxd_status_unknown_error;
    amxd_object_t* cpu_obj = NULL;
    int rv = -1;
    bool enable = false;
    const char* old_scaling_governor = NULL;
    const char* scaling_governor = NULL;
    amxc_var_t dvfs_params;
    amxc_var_t cpu_params;
    amxc_string_t alias_str;

    amxc_string_init(&alias_str, 0);
    amxc_var_init(&dvfs_params);
    amxc_var_init(&cpu_params);

    when_true_status(reason != action_param_write, exit, status = amxd_status_function_not_implemented);
    scaling_governor = GET_CHAR(args, NULL);
    amxd_object_get_params(object, &dvfs_params, amxd_dm_access_protected);
    enable = GET_BOOL(&dvfs_params, "Enable");
    old_scaling_governor = GET_CHAR(&dvfs_params, "ScalingGovernor");
    cpu_obj = amxd_object_get_parent(object);
    when_null_trace(cpu_obj, exit, ERROR, "CPU object could not be found");
    status = amxd_object_get_params(cpu_obj, &cpu_params, amxd_dm_access_protected);
    when_failed_trace(status, exit, ERROR, "Could not read parameters from CPU object");
    const char* cpu_name = extract_cpu_name(GET_CHAR(&cpu_params, "Alias"), &alias_str);
    if(enable) {
        rv = set_scaling_governor(cpu_name, scaling_governor);
        when_failed_trace(rv, exit, ERROR, "Failed to write to the scaling_governor file.");
    } else {
        amxc_var_set_cstring_t(args, old_scaling_governor);
    }
    status = amxd_action_param_write(object, param, reason, args, retval, priv);

exit:
    amxc_var_clean(&cpu_params);
    amxc_var_clean(&dvfs_params);
    amxc_string_clean(&alias_str);
    SAH_TRACEZ_OUT(ME);
    return status;
}

static bool is_valid_scaling_governor(const char* cpu_name, cstring_t scaling_governor) {
    bool retval = false;
    char* value_str = NULL;
    amxc_var_t scaling_available_frequencies;

    value_str = read_scaling_governors(cpu_name, "scaling_available_governors");
    amxc_var_set(csv_string_t, &scaling_available_frequencies, value_str);
    amxc_var_cast(&scaling_available_frequencies, AMXC_VAR_ID_LIST);

    amxc_var_for_each(param, &scaling_available_frequencies) {
        const char* value = amxc_var_constcast(cstring_t, param);
        if(strcmp(value, scaling_governor) == 0) {
            retval = true;
            goto exit;
        }
    }

exit:
    free(value_str);
    return retval;
}

amxd_status_t _scaling_governor_check(UNUSED amxd_object_t* object,
                                      UNUSED amxd_param_t* param,
                                      amxd_action_t reason,
                                      const amxc_var_t* const args,
                                      UNUSED amxc_var_t* const retval,
                                      UNUSED void* priv) {
    amxd_status_t status = amxd_status_unknown_error;
    amxd_object_t* dvfs_obj = object;
    amxd_object_t* cpu_obj = NULL;
    cstring_t scaling_governor = NULL;
    amxc_var_t cpu_params;
    amxc_string_t alias_str;

    amxc_var_init(&cpu_params);
    amxc_string_init(&alias_str, 0);
    when_true_status(reason != action_param_validate, exit, status = amxd_status_function_not_implemented);
    scaling_governor = amxc_var_dyncast(cstring_t, args);
    cpu_obj = amxd_object_get_parent(dvfs_obj);
    when_null_trace(cpu_obj, exit, ERROR, "CPU object could not be found");
    status = amxd_object_get_params(cpu_obj, &cpu_params, amxd_dm_access_protected);
    when_failed_trace(status, exit, ERROR, "Could not read parameters from CPU object");
    const char* cpu_name = extract_cpu_name(GET_CHAR(&cpu_params, "Alias"), &alias_str);
    if((cpu_name == NULL) || (cpu_name[0] == '\0')) {
        cpu_name = DEFAULT_CPU_NAME;
    }
    if(!is_valid_scaling_governor(cpu_name, scaling_governor)) {
        status = amxd_status_invalid_value;
        goto exit;
    }

    status = amxd_status_ok;

exit:
    amxc_var_clean(&cpu_params);
    amxc_string_clean(&alias_str);
    free(scaling_governor);
    SAH_TRACEZ_OUT(ME);
    return status;
}

amxd_status_t _frequency_on_read(amxd_object_t* object,
                                 UNUSED amxd_param_t* param,
                                 UNUSED amxd_action_t reason,
                                 UNUSED const amxc_var_t* args,
                                 amxc_var_t* retval,
                                 UNUSED void* priv) {
    SAH_TRACEZ_IN(ME);
    amxd_status_t status = amxd_status_unknown_error;
    amxd_object_t* cpu_obj = NULL;
    uint64_t frequency = 0;
    amxc_var_t cpu_params;
    amxc_string_t alias_str;

    amxc_var_init(&cpu_params);
    amxc_string_init(&alias_str, 0);
    when_true_status(reason != action_param_read, exit, status = amxd_status_function_not_implemented);
    cpu_obj = amxd_object_get_parent(object);
    when_null_trace(cpu_obj, exit, ERROR, "CPU object could not be found");
    status = amxd_object_get_params(cpu_obj, &cpu_params, amxd_dm_access_protected);
    when_failed_trace(status, exit, ERROR, "Could not read parameters from CPU object");
    const char* cpu_name = extract_cpu_name(GET_CHAR(&cpu_params, "Alias"), &alias_str);
    when_null(cpu_name, exit);

    if(strcmp(param->name, "ScalingMinFrequency") == 0) {
        frequency = read_frequency(cpu_name, "scaling_min_freq");
    } else if(strcmp(param->name, "ScalingMaxFrequency") == 0) {
        frequency = read_frequency(cpu_name, "scaling_max_freq");
    } else if(strcmp(param->name, "MaxFrequency") == 0) {
        frequency = read_frequency(cpu_name, "cpuinfo_max_freq");
    } else if(strcmp(param->name, "MinFrequency") == 0) {
        frequency = read_frequency(cpu_name, "cpuinfo_min_freq");
    } else if(strcmp(param->name, "CurrentFrequency") == 0) {
        frequency = read_frequency(cpu_name, "scaling_cur_freq");
    } else {
        status = amxd_status_parameter_not_found;
    }

    when_failed_trace(amxc_var_set_int64_t(retval, frequency), exit, ERROR, "amxc_var_set_int64_t failed");

    status = amxd_status_ok;

exit:
    amxc_var_clean(&cpu_params);
    amxc_string_clean(&alias_str);
    SAH_TRACEZ_OUT(ME);
    return status;
}

amxd_status_t _scaling_governor_on_read(amxd_object_t* object,
                                        UNUSED amxd_param_t* param,
                                        UNUSED amxd_action_t reason,
                                        UNUSED const amxc_var_t* args,
                                        amxc_var_t* retval,
                                        UNUSED void* priv) {
    SAH_TRACEZ_IN(ME);
    amxd_status_t status = amxd_status_unknown_error;
    amxd_object_t* cpu_obj = NULL;
    cstring_t scaling_governor = NULL;
    amxc_var_t cpu_params;
    amxc_string_t alias_str;

    amxc_var_init(&cpu_params);
    amxc_string_init(&alias_str, 0);
    when_true_status(reason != action_param_read, exit, status = amxd_status_function_not_implemented);
    cpu_obj = amxd_object_get_parent(object);
    when_null_trace(cpu_obj, exit, ERROR, "CPU object could not be found");
    status = amxd_object_get_params(cpu_obj, &cpu_params, amxd_dm_access_protected);
    when_failed_trace(status, exit, ERROR, "Could not read parameters from CPU object");
    const char* cpu_name = extract_cpu_name(GET_CHAR(&cpu_params, "Alias"), &alias_str);
    when_null(cpu_name, exit);
    scaling_governor = read_scaling_governor(cpu_name, "scaling_governor");
    when_failed_trace(amxc_var_set_cstring_t(retval, scaling_governor), exit, ERROR, "amxc_var_set_cstring_t failed");

    status = amxd_status_ok;

exit:
    amxc_var_clean(&cpu_params);
    amxc_string_clean(&alias_str);
    free(scaling_governor);
    SAH_TRACEZ_OUT(ME);
    return status;
}

amxd_status_t _scaling_info_on_read(amxd_object_t* object,
                                    amxd_param_t* param,
                                    UNUSED amxd_action_t reason,
                                    UNUSED const amxc_var_t* args,
                                    amxc_var_t* retval,
                                    UNUSED void* priv) {
    SAH_TRACEZ_IN(ME);
    amxd_status_t status = amxd_status_unknown_error;
    amxd_object_t* cpu_obj = NULL;
    csv_string_t scaling_info = NULL;
    amxc_var_t cpu_params;
    amxc_string_t alias_str;

    amxc_var_init(&cpu_params);
    amxc_string_init(&alias_str, 0);
    when_true_status(reason != action_param_read, exit, status = amxd_status_function_not_implemented);
    cpu_obj = amxd_object_get_parent(object);
    when_null_trace(cpu_obj, exit, ERROR, "CPU object could not be found");
    status = amxd_object_get_params(cpu_obj, &cpu_params, amxd_dm_access_protected);
    when_failed_trace(status, exit, ERROR, "Could not read parameters from CPU object");
    const char* cpu_name = extract_cpu_name(GET_CHAR(&cpu_params, "Alias"), &alias_str);
    when_null(cpu_name, exit);
    if(strcmp(param->name, "ScalingAvailableFrequencies") == 0) {
        scaling_info = read_scaling_frequencies(cpu_name, "scaling_available_frequencies");
    } else if(strcmp(param->name, "ScalingAvailableGovernors") == 0) {
        scaling_info = read_scaling_governors(cpu_name, "scaling_available_governors");
    } else {
        status = amxd_status_parameter_not_found;
    }
    when_failed_trace(amxc_var_set_csv_string_t(retval, scaling_info), exit, ERROR, "amxc_var_set_csv_string_t failed");

    status = amxd_status_ok;

exit:
    amxc_var_clean(&cpu_params);
    amxc_string_clean(&alias_str);
    free(scaling_info);
    SAH_TRACEZ_OUT(ME);
    return status;
}
