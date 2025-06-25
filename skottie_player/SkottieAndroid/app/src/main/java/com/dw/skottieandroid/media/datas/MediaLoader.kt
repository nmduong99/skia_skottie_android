package com.dw.skottieandroid.media.datas

import android.annotation.SuppressLint
import android.content.Context
import android.database.Cursor
import android.provider.MediaStore
import android.text.TextUtils
import com.dw.skottieandroid.media.bean.Image
import com.dw.skottieandroid.media.bean.Media
import com.dw.skottieandroid.media.bean.Music
import com.dw.skottieandroid.media.bean.Video
import java.io.File
import java.util.Locale

object MediaLoader {
    fun getAllImage(context: Context): ArrayList<Media> {
        val mediaList = ArrayList<Media>()
        val uri = MediaStore.Images.Media.EXTERNAL_CONTENT_URI
        val orderBy = MediaStore.Images.Media.DATE_MODIFIED
        val cursor = context.contentResolver.query(
            uri,
            null,
            null, null, "$orderBy DESC"
        )
        while (cursor != null && cursor.moveToNext()) {
            try {
                val id = cursor.getLong(cursor.getColumnIndexOrThrow(MediaStore.MediaColumns._ID))
                val path =
                    cursor.getString(cursor.getColumnIndexOrThrow(MediaStore.MediaColumns.DATA))
                val createdTime =
                    cursor.getLong(cursor.getColumnIndexOrThrow(MediaStore.Images.Media.DATE_MODIFIED))

                if (path.lowercase(Locale.getDefault()).endsWith("gif") ||
                    path.lowercase(Locale.getDefault()).endsWith("bmp") ||
                    path.lowercase(Locale.getDefault()).endsWith("tif") ||
                    path.lowercase(Locale.getDefault()).endsWith("tiff")
                ) continue


                if (TextUtils.isEmpty(path)) continue
                val file = File(path)
                val parentFile = file.parentFile ?: continue

                val image = Image(
                    id = id.toInt(),
                    path = path,
                    bucketName = parentFile.absolutePath ?: "",
                    folderName = parentFile.name ?: "",
                    createdTime = createdTime
                )
                mediaList.add(image)
            } catch (e: Exception) {
                e.printStackTrace()
            }
        }
        cursor?.close()
        return mediaList
    }

    @SuppressLint("Range")
    fun getAllVideo(context: Context): ArrayList<Media> {
        val mediaList = ArrayList<Media>()
        val uri = MediaStore.Video.Media.EXTERNAL_CONTENT_URI
        val orderBy = MediaStore.Video.Media.DATE_MODIFIED
        val cursor: Cursor =
            context.contentResolver.query(
                uri,
                null,
                null, null, "$orderBy DESC"
            )!!

        while (cursor.moveToNext()) {
            try {
                val id = cursor.getLong(cursor.getColumnIndexOrThrow(MediaStore.Video.Media._ID))
                val path =
                    cursor.getString(cursor.getColumnIndexOrThrow(MediaStore.Video.Media.DATA))
                val createdTime =
                    cursor.getLong(cursor.getColumnIndexOrThrow(MediaStore.Video.Media.DATE_MODIFIED))
                val duration =
                    cursor.getLong(cursor.getColumnIndex(MediaStore.Video.Media.DURATION))



                if (!path.lowercase(Locale.getDefault()).contains(".mp4")) continue


                if (TextUtils.isEmpty(path)) continue
                val file = File(path)
                if (duration > 1000) {
                    val parentFile = file.parentFile ?: continue
                    val video = Video(
                        id = id.toInt(),
                        path = path,
                        duration = duration,
                        bucketName = parentFile.absolutePath ?: "",
                        folderName = parentFile.name ?: "",
                        createdTime = createdTime
                    )
                    mediaList.add(video)
                }

            } catch (e: Exception) {
                continue
            }
        }
        cursor.close()

        return mediaList
    }

    fun getAllMusics(context: Context): ArrayList<Media> {
        val mediaList =  ArrayList<Media>()
        val uri = MediaStore.Audio.Media.EXTERNAL_CONTENT_URI
        val orderBy = MediaStore.Audio.Media.DATE_MODIFIED
        val cursor: Cursor =
            context.contentResolver.query(
                uri,
                null,
                null, null, "$orderBy DESC"
            )!!

        while (cursor.moveToNext()) {
            try {
                val path =
                    cursor.getString(cursor.getColumnIndexOrThrow(MediaStore.Audio.Media.DATA))

                if (TextUtils.isEmpty(path)) continue
                if (path.lowercase(Locale.getDefault()).endsWith(".ac3")) continue

                val id = cursor.getLong(cursor.getColumnIndexOrThrow(MediaStore.Audio.Media._ID))
                val name =
                    cursor.getString(cursor.getColumnIndexOrThrow(MediaStore.Audio.Media.DISPLAY_NAME))
                val albumId =
                    cursor.getLong(cursor.getColumnIndexOrThrow(MediaStore.Audio.Media.ALBUM_ID))
                val createdTime =
                    cursor.getLong(cursor.getColumnIndexOrThrow(MediaStore.Audio.Media.DATE_MODIFIED))
                val duration =
                    cursor.getLong(cursor.getColumnIndexOrThrow(MediaStore.Audio.Media.DURATION))

                val music = Music(id.toInt(), name, path, albumId, duration, createdTime)
                mediaList.add(music)
            } catch (e: Exception) {
                continue
            }
        }
        cursor.close()

        return mediaList
    }
}
