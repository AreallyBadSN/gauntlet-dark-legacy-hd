    .text
    .globl t_ring
t_ring:                         /* in load_player_geo, r31: the player */
    mr 7,31
    b ring_new
