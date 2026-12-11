package com.solractabmx.pvz

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.itemsIndexed
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

class MainActivity : ComponentActivity() {
    private var handle = 0L

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        handle = NativeBridge.nativeCreate()
        setContent {
            MaterialTheme(colorScheme = darkColorScheme(
                primary = Color(0xFF9CCC65), secondary = Color(0xFFFFD54F),
                background = Color(0xFF101A13), surface = Color(0xFF1B2B20)
            )) {
                var revision by remember { mutableIntStateOf(0) }
                var selected by remember { mutableIntStateOf(0) }
                var message by remember { mutableStateOf("Elige una planta y toca una casilla.") }
                val game = remember(revision) { snapshot() }
                Surface(Modifier.fillMaxSize(), color = Color(0xFF101A13)) {
                    Column(Modifier.fillMaxSize().padding(12.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                        Text("PLANTAS VS. ZOMBIS", color = Color(0xFFB7E075), fontSize = 23.sp, fontWeight = FontWeight.Black)
                        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
                            Stat("☀ " + game.sun, "SOLES")
                            Stat("OLEADA " + game.wave + "/5", "PROGRESO")
                            Stat("☠ " + game.killed, "ELIMINADOS")
                        }
                        Card(colors = CardDefaults.cardColors(containerColor = Color(0xFF1B3322))) {
                            Column(Modifier.padding(9.dp)) {
                                Text("DEFENSA DEL JARDÍN", color = Color.White, fontWeight = FontWeight.Bold)
                                Spacer(Modifier.height(7.dp))
                                LazyVerticalGrid(
                                    columns = GridCells.Fixed(9),
                                    modifier = Modifier.fillMaxWidth().height(250.dp),
                                    horizontalArrangement = Arrangement.spacedBy(3.dp),
                                    verticalArrangement = Arrangement.spacedBy(3.dp)
                                ) {
                                    itemsIndexed(game.cells) { index, cell ->
                                        val row = index / 9
                                        val col = index % 9
                                        val zombie = game.zombies.any { it.row == row && it.col == col }
                                        val emoji = when {
                                            cell.type > 0 -> listOf("", "🌻", "🍄", "🌵", "❄️", "💣")[cell.type]
                                            zombie -> "🧟"
                                            else -> ""
                                        }
                                        Box(
                                            Modifier.aspectRatio(1f)
                                                .background(if ((row + col) % 2 == 0) Color(0xFF527D42) else Color(0xFF416B37), RoundedCornerShape(5.dp))
                                                .border(1.dp, Color(0x557FA56C), RoundedCornerShape(5.dp))
                                                .clickable {
                                                    val ok = if (cell.type > 0) NativeBridge.nativeRemovePlant(handle,row,col)
                                                        else NativeBridge.nativePlacePlant(handle,selected,row,col)
                                                    message = if (ok) "Movimiento realizado." else "No se pudo: revisa soles y casilla."
                                                    revision++
                                                },
                                            contentAlignment = Alignment.Center
                                        ) { Text(emoji, fontSize = 16.sp) }
                                    }
                                }
                                Text("Toca una planta para retirarla o una casilla vacía para colocarla.", color = Color(0xFFC6D6C0), fontSize = 10.sp)
                            }
                        }
                        Text("SELECCIONA TU PLANTA", color = Color(0xFFE6EEDB), fontWeight = FontWeight.Bold)
                        Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
                            listOf("🌻" to 0, "🍄" to 1, "🌵" to 2, "❄️" to 3, "💣" to 4).forEach { (emoji,type) ->
                                val cost = listOf(50,50,100,225,150)[type]
                                Card(Modifier.weight(1f).clickable { selected=type },
                                    colors=CardDefaults.cardColors(containerColor=if(selected==type) Color(0xFF496C35) else Color(0xFF233629))) {
                                    Column(Modifier.fillMaxWidth().padding(vertical=8.dp), horizontalAlignment=Alignment.CenterHorizontally) {
                                        Text(emoji,fontSize=21.sp)
                                        Text(cost.toString(),fontSize=10.sp,color=Color.White)
                                    }
                                }
                            }
                        }
                        Text(message, color=Color(0xFFFFE082), fontSize=12.sp)
                        Spacer(Modifier.weight(1f))
                        Row(horizontalArrangement=Arrangement.spacedBy(8.dp)) {
                            Button(onClick={ NativeBridge.nativeNextTurn(handle); revision++; message="Turno " + snapshot().turn },
                                modifier=Modifier.weight(1f)) { Text("SIGUIENTE TURNO") }
                            Button(onClick={ NativeBridge.nativeStartNewGame(handle); revision++; message="Nueva partida." }) { Text("REINICIAR") }
                        }
                    }
                }
            }
        }
    }

    private fun snapshot(): GameUi {
        val a=NativeBridge.nativeSnapshot(handle)
        if(a.size < 144) return GameUi()
        var p=8
        val cells=List(45) { Cell(a[p],a[p+1],a[p+2]).also { p+=3 } }
        val count=a[p++].coerceAtLeast(0)
        val zombies=mutableListOf<Zombie>()
        repeat(minOf(count,(a.size-p)/7)) {
            zombies += Zombie(a[p],a[p+1],a[p+2],a[p+3]); p+=7
        }
        return GameUi(a[0],a[1],a[2],a[3],a[5],cells,zombies)
    }

    override fun onDestroy() {
        if(handle!=0L) { NativeBridge.nativeDestroy(handle); handle=0L }
        super.onDestroy()
    }

    @Composable private fun Stat(value:String,caption:String) {
        Column(horizontalAlignment=Alignment.CenterHorizontally) {
            Text(value,color=Color.White,fontWeight=FontWeight.Bold,fontSize=14.sp)
            Text(caption,color=Color(0xFFADC2A7),fontSize=9.sp)
        }
    }
    private data class Cell(val type:Int,val health:Int,val max:Int)
    private data class Zombie(val type:Int,val row:Int,val col:Int,val health:Int)
    private data class GameUi(val status:Int=0,val sun:Int=50,val wave:Int=0,val turn:Int=0,val killed:Int=0,
        val cells:List<Cell> = List(45){Cell(0,0,0)},val zombies:List<Zombie> = emptyList())
}
