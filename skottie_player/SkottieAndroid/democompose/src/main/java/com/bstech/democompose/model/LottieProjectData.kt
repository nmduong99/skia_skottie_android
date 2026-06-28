package com.bstech.democompose.model

import android.net.Uri
import android.os.Parcelable
import com.dw.skottie.utils.LottieImageAssetParser
import kotlinx.parcelize.Parcelize

/**
 * Data model for passing Lottie project information between screens
 */
@Parcelize
data class LottieProjectData(
    val lottieFileUri: Uri,
    val lottieFileName: String,
    val imageAssets: List<LottieImageAssetParser.LottieImageAsset>,
    val selectedImageUris: List<Uri>
) : Parcelable {
    val isValid: Boolean
        get() = imageAssets.size == selectedImageUris.size && imageAssets.isNotEmpty()
}
