package com.bstech.democompose.ui

import android.net.Uri
import android.text.TextUtils
import android.util.Log
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material.icons.filled.PlayArrow
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.viewinterop.AndroidView
import androidx.lifecycle.compose.LocalLifecycleOwner
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.LifecycleEventObserver
import androidx.navigation.NavHostController
import com.bstech.democompose.utils.toPath
import com.dw.skottie.gl.SkottieGLSurfaceView
import com.dw.skottie.utils.LottieImageAssetParser

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun LottiePlayerScreen(
    navController: NavHostController,
    lottieFileUri: Uri,
    lottieFileName: String,
    imageAssets: List<LottieImageAssetParser.LottieImageAsset>,
    selectedImageUris: List<Uri>
) {
    val context = LocalContext.current
    val lifecycleOwner = LocalLifecycleOwner.current

    var isPlaying by remember { mutableStateOf(false) }
    var skottieView by remember { mutableStateOf<SkottieGLSurfaceView?>(null) }
    var isInitialized by remember { mutableStateOf(false) }
    var seekProgress by remember { mutableStateOf(0f) }
    var isSeeking by remember { mutableStateOf(false) }
    var animationDuration by remember { mutableStateOf(1000L) }

    // Handle lifecycle
    DisposableEffect(lifecycleOwner) {
        val observer = LifecycleEventObserver { _, event ->
            when (event) {
                Lifecycle.Event.ON_PAUSE -> {
                    skottieView?.pause()
                    isPlaying = false
                }
                Lifecycle.Event.ON_DESTROY -> {
                    skottieView?.pause()
                    skottieView?.release()
                }
                else -> {}
            }
        }
        lifecycleOwner.lifecycle.addObserver(observer)
        onDispose {
            lifecycleOwner.lifecycle.removeObserver(observer)
            skottieView?.pause()
            skottieView?.release()
        }
    }

    // Update progress periodically when playing
    LaunchedEffect(isPlaying, isSeeking) {
        if (isPlaying && !isSeeking) {
            while (true) {
                kotlinx.coroutines.delay(16) // ~60fps
                skottieView?.let { view ->
                    // Get actual progress from native renderer
                    seekProgress = view.getCurrentProgress()
                }
            }
        }
    }

    Scaffold(
        topBar = {
            TopAppBar(
                title = {
                    Text(
                        text = lottieFileName,
                        style = MaterialTheme.typography.titleMedium,
                        fontWeight = FontWeight.SemiBold
                    )
                },
                navigationIcon = {
                    IconButton(onClick = { navController.popBackStack() }) {
                        Icon(
                            imageVector = Icons.AutoMirrored.Filled.ArrowBack,
                            contentDescription = "Back"
                        )
                    }
                },
                colors = TopAppBarDefaults.topAppBarColors(
                    containerColor = MaterialTheme.colorScheme.surface
                )
            )
        }
    ) { paddingValues ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(paddingValues)
        ) {
            // Info card at top
            Card(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(16.dp),
                colors = CardDefaults.cardColors(
                    containerColor = MaterialTheme.colorScheme.surface.copy(alpha = 0.9f)
                ),
                shape = RoundedCornerShape(8.dp)
            ) {
                Column(
                    modifier = Modifier.padding(12.dp),
                    horizontalAlignment = Alignment.CenterHorizontally,
                    verticalArrangement = Arrangement.spacedBy(4.dp)
                ) {
                    Text(
                        text = "${imageAssets.size} images loaded",
                        style = MaterialTheme.typography.bodySmall,
                        fontWeight = FontWeight.Medium
                    )
                    if (!isInitialized) {
                        Row(
                            horizontalArrangement = Arrangement.spacedBy(8.dp),
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            CircularProgressIndicator(
                                modifier = Modifier.size(16.dp),
                                strokeWidth = 2.dp
                            )
                            Text(
                                text = "Loading animation...",
                                style = MaterialTheme.typography.bodySmall,
                                color = MaterialTheme.colorScheme.onSurfaceVariant
                            )
                        }
                    }
                }
            }

            // Skottie Animation View
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .weight(1f)
            ) {
                AndroidView(
                    factory = { ctx ->
                        SkottieGLSurfaceView(ctx).apply {
                            skottieView = this

                            // Prepare image paths JSON
                            val imagePaths = selectedImageUris.map { uri ->
                                // Convert Uri to real file path using extension function
                                uri.toPath(context)
                            }

                            // Create JSON string with image paths
                            val jsonString = "[${TextUtils.join(",", imagePaths.map { "\"$it\"" })}]"
                            Log.d("LottiePlayerScreen", "Image paths JSON: $jsonString")
                            Log.d("LottiePlayerScreen", "Image count: ${imagePaths.size}")

                            // Load animation
                            post {
                                try {
                                    context.contentResolver.openInputStream(lottieFileUri)?.use { inputStream ->
                                        setSource(inputStream, jsonString)
                                        // Get duration after loading
                                        animationDuration = getDuration()
                                        isInitialized = true
                                        // Auto play after loading
                                        play()
                                        isPlaying = true
                                        Log.d("LottiePlayerScreen", "Animation duration: ${animationDuration}ms")
                                    }
                                } catch (e: Exception) {
                                    Log.e("LottiePlayerScreen", "Error loading animation", e)
                                }
                            }

                            // Handle click to play/pause
                            setOnClickListener {
                                if ((it as SkottieGLSurfaceView).isPlaying()) {
                                    it.pause()
                                    isPlaying = false
                                } else {
                                    it.play()
                                    isPlaying = true
                                }
                            }
                        }
                    },
                    modifier = Modifier.fillMaxSize()
                )
            }

            // Controls section at bottom
            if (isInitialized) {
                Card(
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(16.dp),
                    colors = CardDefaults.cardColors(
                        containerColor = MaterialTheme.colorScheme.surface
                    ),
                    shape = RoundedCornerShape(12.dp),
                    elevation = CardDefaults.cardElevation(defaultElevation = 4.dp)
                ) {
                    Column(
                        modifier = Modifier
                            .fillMaxWidth()
                            .padding(16.dp),
                        verticalArrangement = Arrangement.spacedBy(8.dp)
                    ) {
                        // Progress info and slider
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween,
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            Text(
                                text = formatProgress(seekProgress),
                                style = MaterialTheme.typography.bodyMedium,
                                fontWeight = FontWeight.Medium,
                                color = MaterialTheme.colorScheme.primary
                            )
                            Text(
                                text = formatDuration(animationDuration),
                                style = MaterialTheme.typography.bodySmall,
                                color = MaterialTheme.colorScheme.onSurfaceVariant
                            )
                        }

                        Slider(
                            value = seekProgress,
                            onValueChange = { newProgress ->
                                seekProgress = newProgress
                                isSeeking = true
                                skottieView?.seek(newProgress)
                            },
                            onValueChangeFinished = {
                                isSeeking = false
                                skottieView?.clearManualSeek()
                                // If was playing, resume playing
                                if (isPlaying) {
                                    skottieView?.play()
                                }
                            },
                            modifier = Modifier.fillMaxWidth(),
                            colors = SliderDefaults.colors(
                                thumbColor = MaterialTheme.colorScheme.primary,
                                activeTrackColor = MaterialTheme.colorScheme.primary,
                                inactiveTrackColor = MaterialTheme.colorScheme.surfaceVariant
                            )
                        )

                        // Play/Pause button
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.Center
                        ) {
                            FilledIconButton(
                                onClick = {
                                    skottieView?.let { view ->
                                        if (view.isPlaying()) {
                                            view.pause()
                                            isPlaying = false
                                        } else {
                                            view.play()
                                            isPlaying = true
                                        }
                                    }
                                },
                                modifier = Modifier.size(56.dp),
                                colors = IconButtonDefaults.filledIconButtonColors(
                                    containerColor = MaterialTheme.colorScheme.primaryContainer
                                )
                            ) {
                                if (isPlaying) {
                                    Text(
                                        text = "⏸",
                                        style = MaterialTheme.typography.headlineMedium,
                                        color = MaterialTheme.colorScheme.onPrimaryContainer
                                    )
                                } else {
                                    Icon(
                                        imageVector = Icons.Default.PlayArrow,
                                        contentDescription = "Play",
                                        tint = MaterialTheme.colorScheme.onPrimaryContainer,
                                        modifier = Modifier.size(32.dp)
                                    )
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

/**
 * Format progress value (0.0 - 1.0) to percentage string
 */
private fun formatProgress(progress: Float): String {
    return "${(progress * 100).toInt()}%"
}

/**
 * Format duration in milliseconds to seconds string
 */
private fun formatDuration(durationMs: Long): String {
    val seconds = durationMs / 1000f
    return String.format("%.1fs", seconds)
}

