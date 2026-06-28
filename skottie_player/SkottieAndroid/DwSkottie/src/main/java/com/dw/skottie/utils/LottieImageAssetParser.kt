package com.dw.skottie.utils

import android.os.Parcelable
import android.util.JsonReader
import kotlinx.parcelize.Parcelize
import java.io.InputStream
import java.io.InputStreamReader

/**
 * Optimized Lottie JSON parser
 *
 * - Streaming parse (JsonReader)
 * - Only parses `assets`
 * - Only keeps assets with id = image_<index>
 * - Zero reflection, minimal allocations
 */
object LottieImageAssetParser {

    private val IMAGE_ID_REGEX = Regex("""^image_\d+$""")

    @Parcelize
    data class LottieImageAsset(
        val id: String,
        val width: Int,
        val height: Int,
//        val fileName: String?,
//        val dir: String?
    ) : Parcelable

    /**
     * Parse Lottie JSON and extract image assets only
     */
    fun parse(input: InputStream): List<LottieImageAsset> {
        val reader = JsonReader(InputStreamReader(input, Charsets.UTF_8))
        val result = ArrayList<LottieImageAsset>(8)

        reader.beginObject()
        while (reader.hasNext()) {
            when (reader.nextName()) {
                "assets" -> parseAssetsArray(reader, result)
                else -> reader.skipValue()
            }
        }
        reader.endObject()
        reader.close()

        return result
    }

    private fun parseAssetsArray(
        reader: JsonReader,
        out: MutableList<LottieImageAsset>
    ) {
        reader.beginArray()

        while (reader.hasNext()) {
            var id: String? = null
            var w = 0
            var h = 0
//            var p: String? = null
//            var u: String? = null

            reader.beginObject()
            while (reader.hasNext()) {
                when (reader.nextName()) {
                    "id" -> id = reader.nextString()
                    "w" -> w = reader.nextInt()
                    "h" -> h = reader.nextInt()
//                    "p" -> p = reader.nextString()
//                    "u" -> u = reader.nextString()
                    else -> reader.skipValue()
                }
            }
            reader.endObject()

            // filter sớm – không tạo object nếu không match
            if (id != null && IMAGE_ID_REGEX.matches(id)) {
                out += LottieImageAsset(
                    id = id,
                    width = w,
                    height = h,
//                    fileName = p,
//                    dir = u
                )
            }
        }

        reader.endArray()
    }
}
