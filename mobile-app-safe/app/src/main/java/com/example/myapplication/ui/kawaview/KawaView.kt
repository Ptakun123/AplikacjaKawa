package com.example.myapplication.ui.kawaview

import androidx.activity.compose.BackHandler
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.Text
import androidx.compose.material3.Scaffold
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle

@Composable
fun AddKawaView(
    viewModel: KawaViewModel,
    onNavigateToWypicie: () -> Unit) {

    val kawaList by viewModel.kawaList.collectAsStateWithLifecycle()
    val snackBarHostState = remember { SnackbarHostState() }
    val contentResolver = LocalContext.current.contentResolver
    val bmpPicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) {
            viewModel.importujBmp { contentResolver.openInputStream(uri) }
        }
    }

    LaunchedEffect(Unit) { // 'Unit' sprawia, że nasłuch odpala się tylko raz przy starcie widoku
        viewModel.uiEvents.collect { event ->
            when (event) {
                is UiEventKawa.ShowSnackbar -> {
                    // Compose pokazuje Snackbar w bezpieczny sposób
                    snackBarHostState.showSnackbar(message = event.message)
                }
                is UiEventKawa.NavigateBack -> {
                    // Tu w przyszłości możesz wywołać nawigację po sukcesie
                }
            }
        }
    }

    // Główny kontener (odpowiednik pionowego LinearLayout)
    Scaffold(
        snackbarHost = {SnackbarHost(hostState = snackBarHostState)}
    ) { paddingValues ->
        val frame = viewModel.bmpFrame
        if (frame != null && viewModel.editingBmp) {
            BackHandler { viewModel.showBmpEditor(false) }
            BmpEditor(
                frame = frame,
                busy = viewModel.bmpBusy,
                onEdit = viewModel::editBmp,
                onDone = { viewModel.showBmpEditor(false) },
                modifier = Modifier.padding(paddingValues)
            )
            return@Scaffold
        }
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(paddingValues)// match_parent w obu kierunkach
                .verticalScroll(rememberScrollState())
                .padding(24.dp),         // padding od krawędzi ekranu
            //verticalArrangement = Arrangement.Center, // Wyśrodkuj w pionie
            horizontalAlignment = Alignment.CenterHorizontally // Wyśrodkuj w poziomie
        ) {
            NazwaTextField(value = viewModel.nazwa, onValueChange = { text -> viewModel.nazwa = text })
            KrajTextField(value = viewModel.kraj, onValueChange = { text -> viewModel.kraj = text })
            PalenieTextField(value = viewModel.palenie, onValueChange = { text -> viewModel.palenie = text })
            GatunekTextField(value = viewModel.gatunek, onValueChange = { text -> viewModel.gatunek = text })
            OpisTextField(value = viewModel.opis, onValueChange = { text -> viewModel.opis = text })
            DodajKaweButton(onClick = {viewModel.zapiszKawe()})
            ImportujBmpButton(
                importingBmp = viewModel.bmpBusy,
                onClick = {
                    bmpPicker.launch(arrayOf("image/bmp", "image/x-bmp", "image/x-ms-bmp"))
                }
            )
            frame?.let {
                val bitmap = it.preview
                Image(
                    bitmap = remember(bitmap) { bitmap.asImageBitmap() },
                    contentDescription = "Podgląd pliku BMP",
                    modifier = Modifier.fillMaxWidth().heightIn(max = 240.dp)
                )
                Button(enabled = !viewModel.bmpBusy, onClick = { viewModel.showBmpEditor(true) }) {
                    Text("Edytuj BMP")
                }
            }
            ListaKawText(kawaList)
            GoToWypicieButton({ onNavigateToWypicie() })
        }
    }
}

