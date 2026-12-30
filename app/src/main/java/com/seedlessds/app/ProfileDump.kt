package com.seedlessds.app

import android.content.Context
import android.os.Process
import android.provider.DocumentsContract
import com.seedlessds.app.emu.RomLibrary
import com.seedlessds.core.SeedlessCore
import java.io.File

/** Saves the optimization profile next to the log. Does nothing in a normal build. */
object ProfileDump {
    fun save(ctx: Context) {
        val app = ctx.applicationContext
        Thread({ write(app) }, "seedless-profile").start()
    }

    @Synchronized private fun write(ctx: Context) {
        try {
            val name = "SeedlessDS-${Process.myPid()}.profraw"
            val file = File(ctx.filesDir, name)
            if (!SeedlessCore.writeProfile(file.absolutePath)) return
            val root = RomLibrary.folders(ctx).firstOrNull() ?: return
            val parent = DocumentsContract.buildDocumentUriUsingTree(root, DocumentsContract.getTreeDocumentId(root))
            val target = AppLog.findChild(ctx, root, name)?.first
                ?: DocumentsContract.createDocument(ctx.contentResolver, parent, "application/octet-stream", name) ?: return
            ctx.contentResolver.openOutputStream(target, "wt")?.use { out -> file.inputStream().use { it.copyTo(out) } }
            AppLog.i("profile", "saved $name (${file.length()} bytes)")
            file.delete()
        } catch (t: Throwable) {
            AppLog.e("profile", "profile not saved", t)
        }
    }
}
