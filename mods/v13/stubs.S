    .text
    .globl orig_movie
orig_movie:                     /* the game's own player: its first instruction and then on in the original */
    mflr 0
    b PlayVQMovie_4
