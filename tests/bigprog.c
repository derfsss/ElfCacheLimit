/*
 * A program with 20 MB of code, for cachetest.
 *
 * Copyright (c) 2026 Richard Gibbs
 * SPDX-License-Identifier: MIT
 */
__asm__(".section .text\n\t.space 20971520\n\t.previous");

int main(void)
{
    return 0;
}
