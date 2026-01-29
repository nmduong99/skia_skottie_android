package com.bstech.democompose

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.lifecycle.viewmodel.compose.viewModel
import androidx.navigation.compose.NavHost
import androidx.navigation.compose.composable
import androidx.navigation.compose.rememberNavController
import com.bstech.democompose.ui.BaseScreen
import com.bstech.democompose.ui.HomeScreen
import com.bstech.democompose.ui.LottiePlayerScreen
import com.bstech.democompose.ui.theme.SkottieAndroidTheme

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()

        setContent {
            SkottieAndroidTheme {
                BaseScreen {
                    val navController = rememberNavController()
                    val viewModel: SkottieViewModel = viewModel()

                    NavHost(navController = navController, startDestination = "home") {
                        composable("home") {
                            HomeScreen(navController, viewModel)
                        }
                        composable("player") {
                            val projectData = viewModel.lottieProjectData.value
                            if (projectData != null && projectData.isValid) {
                                LottiePlayerScreen(
                                    navController = navController,
                                    lottieFileUri = projectData.lottieFileUri,
                                    lottieFileName = projectData.lottieFileName,
                                    imageAssets = projectData.imageAssets,
                                    selectedImageUris = projectData.selectedImageUris
                                )
                            }
                        }
                    }
                }
            }
        }
    }
}
