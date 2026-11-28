// =============================================================================
//  THE CASTLE - harness di test senza Unreal
//
//  Compila solo il core del gioco (Source/TheCastle/Private/Core), lo fa girare
//  con una sequenza di comandi e salva screenshot BMP e l'audio in WAV.
//  Serve a verificare il port (logica, grafica, audio) senza aprire l'editor.
//
//  Uso:  castle_headless [cartella_output]
//  Script dei comandi (frame a 50 Hz):
//    - attesa del titolo, SPAZIO = 1 giocatore EASY
//    - il giocatore cammina e salta nella prima stanza
//    - Q (debug) per attraversare alcune stanze
// =============================================================================
#include "../../Source/TheCastle/Private/Core/CastleMachine.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
	void WriteBMP(const std::string& path, const uint32_t* px, int w, int h)
	{
		FILE* f = std::fopen(path.c_str(), "wb");
		if (!f)
			return;
		const int rowBytes = w * 3;
		const int pad = (4 - rowBytes % 4) % 4;
		const int dataSize = (rowBytes + pad) * h;
		unsigned char hdr[54] = { 'B', 'M' };
		auto put32 = [&](int off, uint32_t v) { for (int i = 0; i < 4; i++) hdr[off + i] = (unsigned char)(v >> (8 * i)); };
		put32(2, 54 + dataSize);
		put32(10, 54);
		put32(14, 40);
		put32(18, (uint32_t)w);
		put32(22, (uint32_t)h);
		hdr[26] = 1;
		hdr[28] = 24;
		put32(34, dataSize);
		std::fwrite(hdr, 1, 54, f);
		std::vector<unsigned char> row(rowBytes + pad, 0);
		for (int y = h - 1; y >= 0; y--)
		{
			for (int x = 0; x < w; x++)
			{
				uint32_t c = px[y * w + x];
				row[x * 3 + 0] = (unsigned char)(c & 0xFF);
				row[x * 3 + 1] = (unsigned char)((c >> 8) & 0xFF);
				row[x * 3 + 2] = (unsigned char)((c >> 16) & 0xFF);
			}
			std::fwrite(row.data(), 1, row.size(), f);
		}
		std::fclose(f);
	}

	void WriteWAV(const std::string& path, const std::vector<int16_t>& s, int rate)
	{
		FILE* f = std::fopen(path.c_str(), "wb");
		if (!f)
			return;
		uint32_t dataBytes = (uint32_t)(s.size() * 2);
		auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
		auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
		std::fwrite("RIFF", 1, 4, f); w32(36 + dataBytes);
		std::fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(1); w32((uint32_t)rate); w32((uint32_t)rate * 2); w16(2); w16(16);
		std::fwrite("data", 1, 4, f); w32(dataBytes);
		std::fwrite(s.data(), 2, s.size(), f);
		std::fclose(f);
	}

	// Comandi per intervallo di frame [from, to)
	struct Step
	{
		int From, To;
		CastleMachine::InputState In;
	};

	CastleMachine::InputState Press(void (*set)(CastleMachine::InputState&))
	{
		CastleMachine::InputState in;
		set(in);
		return in;
	}
}

int main(int argc, char** argv)
{
	std::string outDir = (argc > 1) ? argv[1] : ".";

	// castle_headless <out> rooms : uno screenshot per ogni stanza (visualizzatore di debug)
	if (argc > 2 && std::strcmp(argv[2], "rooms") == 0)
	{
		CastleMachine::StartRoomViewer();
		std::vector<uint32_t> px(CastleMachine::ScreenWidth * CastleMachine::ScreenHeight);
		for (int r = 0; r < 28; r++)
		{
			CastleMachine::ShowRoom(r);
			for (int f = 0; f < 5; f++)
				CastleMachine::StepFrame();
			CastleMachine::RenderFrame(px.data());
			char name[64];
			std::snprintf(name, sizeof(name), "/room_%02d.bmp", r);
			WriteBMP(outDir + name, px.data(), CastleMachine::ScreenWidth, CastleMachine::ScreenHeight);
		}
		CastleMachine::Stop();
		std::printf("Stanze salvate\n");
		return 0;
	}

	// castle_headless <out> esc : verifica che ESC nel menu iniziale chiuda il gioco
	if (argc > 2 && std::strcmp(argv[2], "esc") == 0)
	{
		CastleMachine::Start();
		std::vector<uint32_t> px(CastleMachine::ScreenWidth * CastleMachine::ScreenHeight);
		for (int f = 0; f < 200; f++)
		{
			CastleMachine::InputState in;
			in.Escape = (f >= 10 && f < 13) || (f >= 60 && f < 64); // Il primo ESC tenuto all'avvio
			CastleMachine::SetInput(in);
			if (f == 50)
			{
				CastleMachine::RenderFrame(px.data());
				WriteBMP(outDir + "/title_esc.bmp", px.data(), CastleMachine::ScreenWidth, CastleMachine::ScreenHeight);
			}
			if (!CastleMachine::StepFrame())
			{
				std::printf("Gioco terminato al frame %d, uscita richiesta: %s\n", f, CastleMachine::ExitRequested() ? "si" : "no");
				CastleMachine::Stop();
				return CastleMachine::ExitRequested() ? 0 : 1;
			}
		}
		std::printf("ESC non ha chiuso il gioco\n");
		CastleMachine::Stop();
		return 1;
	}

	std::vector<Step> script = {
		{ 100, 104, Press([](CastleMachine::InputState& i) { i.Space = true; }) },  // Inizia (1P, EASY)
		{ 200, 260, Press([](CastleMachine::InputState& i) { i.Left = true; }) },   // Cammina a sinistra
		{ 270, 274, Press([](CastleMachine::InputState& i) { i.Up = true; }) },     // Salta
		{ 300, 360, Press([](CastleMachine::InputState& i) { i.Right = true; }) },  // Cammina a destra
		{ 400, 403, Press([](CastleMachine::InputState& i) { i.KeyQ = true; }) },   // Debug: stanza 2
		{ 450, 453, Press([](CastleMachine::InputState& i) { i.KeyQ = true; }) },   // Stanza 3
		{ 500, 503, Press([](CastleMachine::InputState& i) { i.KeyQ = true; }) },   // Stanza 4
	};
	const int shots[] = { 50, 150, 230, 280, 380, 420, 470, 520, 600 };
	const int totalFrames = 620;
	const int sampleRate = 44100;

	CastleMachine::Start();
	if (!CastleMachine::IsRunning())
	{
		std::printf("Il thread di gioco non e' partito\n");
		return 1;
	}

	std::vector<uint32_t> frame(CastleMachine::ScreenWidth * CastleMachine::ScreenHeight);
	std::vector<int16_t> audio;
	std::vector<int16_t> chunk(sampleRate / CastleMachine::FrameRate);

	for (int f = 0; f < totalFrames; f++)
	{
		CastleMachine::InputState in;
		for (const Step& s : script)
			if (f >= s.From && f < s.To)
				in = s.In;
		CastleMachine::SetInput(in);

		if (!CastleMachine::StepFrame())
		{
			std::printf("Il thread di gioco si e' fermato al frame %d\n", f);
			break;
		}

		CastleMachine::RenderAudio(chunk.data(), (int)chunk.size(), sampleRate);
		audio.insert(audio.end(), chunk.begin(), chunk.end());

		for (int s : shots)
		{
			if (s == f)
			{
				CastleMachine::RenderFrame(frame.data());
				char name[64];
				std::snprintf(name, sizeof(name), "/frame_%04d.bmp", f);
				WriteBMP(outDir + name, frame.data(), CastleMachine::ScreenWidth, CastleMachine::ScreenHeight);
				std::printf("Salvato %s\n", name + 1);
			}
		}
	}

	WriteWAV(outDir + "/audio.wav", audio, sampleRate);
	std::printf("Salvato audio.wav (%.1f s)\n", audio.size() / (double)sampleRate);

	CastleMachine::Stop();
	return 0;
}
