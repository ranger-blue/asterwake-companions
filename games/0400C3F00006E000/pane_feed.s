/* Runs in the game, in place of one instruction of its interface draw setup (load_plan.json says
   which): it notes the pane being drawn in the mailbox the module reads, does what that instruction did
   and goes back. The mailbox holds a count of the panes noted and, from offset 8, a ring of 4096.
   There x23 and x22 are the pane's registers, and x9 to x11 are saved because the game may hold values in them.
   No flag is written. tools/load_plan.py fills in the addresses at the labels. */
    .text
    stp x9, x10, [sp, #-32]!
    str x11, [sp, #16]
    /* A pane's draw has x22 == x23 - 0x20, and the pane starts at x23 - 0x70 */
    sub x9, x23, #0x20
    eor x9, x9, x22
    cbnz x9, done
mailbox_page:
    adrp x9, .
mailbox_low:
    add x9, x9, #0
    ldr w10, [x9]
    and x11, x10, #0xfff
    add x11, x9, x11, lsl #3
    sub x10, x23, #0x70
    str x10, [x11, #8]
    /* A release store: the pane is in the ring before the count says so */
    ldr w10, [x9]
    add w10, w10, #1
    stlr w10, [x9]
done:
    ldr x11, [sp, #16]
    ldp x9, x10, [sp], #32
    str w8, [x25, #0xd8]
back:
    b .
