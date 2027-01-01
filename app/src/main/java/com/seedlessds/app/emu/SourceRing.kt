package com.seedlessds.app.emu

/* The last few pictures of the game, kept as they come out of the core. The main screen is shown a frame or two
 * late to match the external one: keeping the small pictures instead of the enlarged ones leaves one draw per
 * screen, straight to the panel. */
internal class SourceRing(val delay: Int, first: Pair, private val create: () -> Pair) {
    class Pair(val top: Int, val bottom: Int) {
        /* What the textures were made for, so a change of scale or format remakes each one in its own turn. */
        var format: Any? = null
    }

    /* One being written, [delay] waiting, one still on its way to the panel. */
    val pairs: Array<Pair> = Array(delay + 2) { if (it == 0) first else create() }
    private var written = 0

    fun at(number: Long): Pair = pairs[(number % pairs.size).toInt()]

    /* Call once after writing picture [number]; gives the one to show. */
    fun shown(number: Long): Pair {
        if (written <= delay) written++
        return at(if (written > delay) number - delay else number)
    }
}
