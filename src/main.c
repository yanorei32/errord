#define _WIN32_WINNT 0x0501
#include <winsock2.h>

#include <Windows.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
	LONG uType;
	char caption[512];
} ErrorArgument;

DWORD WINAPI errorThread(LPVOID lpParam) {
	ErrorArgument *e = (ErrorArgument *)lpParam;
	MessageBoxA(NULL, e->caption, e->caption, e->uType);
	return 0;
}

DWORD WINAPI errorCloseThread(LPVOID lpParam) {
	Sleep(3000); // ms

	ErrorArgument *e = (ErrorArgument *)lpParam;
	HWND hwnd = FindWindowA("#32770", e->caption);

	if (hwnd) {
		PostMessageA(hwnd, WM_CLOSE, 0, 0);
	}

	free(e);
	return 0;
}

int main(int argc, char **argv) {
	WSADATA wsa;
	SOCKET sock;
	struct sockaddr_in server, client;
	int client_len, recv_len;
	char buffer[512];

	char *wavefile_name = "Windows XP Critical Stop.wav";
	char *registry_name = "SystemHand";
	int uType = MB_ICONERROR | MB_OK;

	if (argc == 1) {
		// do nothing
	} else if (argc == 4) {
		registry_name = argv[1];
		wavefile_name = argv[2];
		uType = atoi(argv[3]);
	} else {
		printf("%s [REGISTRY_NAME] [WAVEFILE_NAME] [uType]\n", argv[0]);
		return 1;
	}

	if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
		printf("WSAStartup failed. Error Code: %d\n", WSAGetLastError());
		return 1;
	}

	if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) == INVALID_SOCKET) {
		printf("Could not create socket: %d\n", WSAGetLastError());
		WSACleanup();
		return 1;
	}

	server.sin_family = AF_INET;
	server.sin_addr.s_addr = INADDR_ANY;
	server.sin_port = htons(8888);

	if (bind(sock, (struct sockaddr *)&server, sizeof(server)) ==
		SOCKET_ERROR) {
		printf("Bind failed with error code: %d\n", WSAGetLastError());
		closesocket(sock);
		WSACleanup();
		return 1;
	}

	printf("UDP server listening on port 8888...\n");
	char soundPath[MAX_PATH];
	char currentDir[MAX_PATH];
	char registryPath[MAX_PATH];

	sprintf(registryPath, "AppEvents\\Schemes\\Apps\\.Default\\%s\\.Current",
			registry_name);

	GetCurrentDirectory(MAX_PATH, currentDir);

	int id = 0;

	while (1) {
		client_len = sizeof(client);
		memset(buffer, 0, sizeof(buffer));

		recv_len = recvfrom(sock, buffer, sizeof(buffer) - 1, 0,
							(struct sockaddr *)&client, &client_len);

		if (recv_len == SOCKET_ERROR) {
			printf("recvfrom() failed with error code: %d\n",
				   WSAGetLastError());

			break;
		}

		DWORD threadId;

		if ((buffer[0] & 0xF0) == 0x90) {
			int _channel = buffer[0] & 0x0F;

			int note = buffer[1];
			printf("NOTE ON %d\n", note);

			HKEY hKey;
			LPCSTR valueName = NULL;

			LONG result = RegCreateKeyExA(HKEY_CURRENT_USER, registryPath, 0,
										  NULL, REG_OPTION_NON_VOLATILE,
										  KEY_WRITE, NULL, &hKey, NULL);

			if (result != ERROR_SUCCESS) {
				printf("RegCreateKeyEx failed: %d\n", result);
				continue;
			}

			sprintf(soundPath, "%s\\assets\\%s.notes\\%d.wav", currentDir,
					wavefile_name, note);

			result = RegSetValueExA(hKey, valueName, 0, REG_SZ,
									(const BYTE *)soundPath,
									(DWORD)(strlen(soundPath) + 1));

			if (result != ERROR_SUCCESS) {
				printf("RegSetValueEx failed: %d\n", result);
				RegCloseKey(hKey);
				continue;
			}

			RegCloseKey(hKey);

			ErrorArgument *ptr = (ErrorArgument *)malloc(sizeof(ErrorArgument));
			ptr->uType = uType;
			sprintf(ptr->caption, "NOTE: %d (id: %d)", note, id++);

			CreateThread(NULL, 0, errorThread, (LPVOID)ptr, 0, &threadId);
			CreateThread(NULL, 0, errorCloseThread, (LPVOID)ptr, 0, &threadId);
		}
	}

	closesocket(sock);
	WSACleanup();
	return 0;
}
