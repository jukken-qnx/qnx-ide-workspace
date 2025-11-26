/*
 * Copyright 2018, 2023, BlackBerry Limited.
 *
 * Licensed under the Apache License, Version 2.0 (the "License"). You
 * may not reproduce, modify or distribute this software except in
 * compliance with the License. You may obtain a copy of the License
 * at: http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" basis,
 * WITHOUT WARRANTIES OF ANY KIND, either express or implied.
 *
 * This file may contain contributions from others, either as
 * contributors under the License or as licensors under other terms.
 * Please review this entire file for other proprietary rights or license
 * notices, as well as the QNX Development Suite License Guide at
 * http://licensing.qnx.com/license-guide/ for other information.
 */

#include "proto.h"

static pll_helper_data_rec_t pll_helper_data[] =
{
     { .fbdiv = 25 , .cp =  3 , .res =  10 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 26 , .cp =  3 , .res =  10 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 27 , .cp =  4 , .res =  6 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 28 , .cp =  4 , .res =  6 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 29 , .cp =  4 , .res =  6 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 30 , .cp =  4 , .res =  6 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 31 , .cp =  6 , .res =  1 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 32 , .cp =  6 , .res =  1 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 33 , .cp =  4 , .res =  10 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 34 , .cp =  5 , .res =  6 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 35 , .cp =  5 , .res =  6 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 36 , .cp =  5 , .res =  6 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 37 , .cp =  5 , .res =  6 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  1000} ,
     { .fbdiv = 38 , .cp =  5 , .res =  6 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  975} ,
     { .fbdiv = 39 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  950} ,
     { .fbdiv = 40 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  925} ,
     { .fbdiv = 41 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  900} ,
     { .fbdiv = 42 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  875} ,
     { .fbdiv = 43 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  850} ,
     { .fbdiv = 44 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  850} ,
     { .fbdiv = 45 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  825} ,
     { .fbdiv = 46 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  800} ,
     { .fbdiv = 47 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  775} ,
     { .fbdiv = 48 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  775} ,
     { .fbdiv = 49 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  750} ,
     { .fbdiv = 50 , .cp =  3 , .res =  12 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  750} ,
     { .fbdiv = 51 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  725} ,
     { .fbdiv = 52 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  700} ,
     { .fbdiv = 53 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  700} ,
     { .fbdiv = 54 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  675} ,
     { .fbdiv = 55 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  675} ,
     { .fbdiv = 56 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  650} ,
     { .fbdiv = 57 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  650} ,
     { .fbdiv = 58 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  625} ,
     { .fbdiv = 59 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  625} ,
     { .fbdiv = 60 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  625} ,
     { .fbdiv = 61 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 62 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 63 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 64 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 65 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 66 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 67 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 68 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 69 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 70 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 71 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 72 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 73 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 74 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 75 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 76 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 77 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 78 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 79 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 80 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 81 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 82 , .cp =  3 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 83 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 84 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 85 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 86 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 87 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 88 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 89 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 90 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 91 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 92 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 93 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 94 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 95 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 96 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 97 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 98 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 99 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 100 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 101 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 102 , .cp =  4 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 103 , .cp =  5 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 104 , .cp =  5 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 105 , .cp =  5 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 106 , .cp =  5 , .res =  2 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 107 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 108 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 109 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 110 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 111 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 112 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 113 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 114 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 115 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 116 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 117 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 118 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 119 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 120 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 121 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 122 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 123 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 124 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600} ,
     { .fbdiv = 125 , .cp =  3 , .res =  4 , .lfhf =  3 , .lock_dly =  63 , .lock_cnt =  600}
};

int get_pll_helper_data(int fbdiv, pll_helper_data_rec_t* helper_data)
{
    if (helper_data == NULL)
    {
        slogerr("%s() : bad helper_data pointer", __FUNCTION__);
        return -1;
    }

    if ((fbdiv < 25) || (fbdiv > 125))
    {
        return -1;
    }

    *helper_data = pll_helper_data[fbdiv - 25];

    return 0;
}
