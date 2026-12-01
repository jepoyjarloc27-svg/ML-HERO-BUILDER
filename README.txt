ML HERO BUILDER — C BACKEND / ONLINE EDITION

PROJECT FILES
- index.html  Original uploaded interface, design and decision-tree flow retained.
- server.c    C HTTP server, HTML hosting and C decision-tree scoring API.
- Dockerfile  Linux/Docker build for online hosting (Render, etc.).
- build.bat   Build the native Windows server using MSYS2 UCRT64 GCC.
- run.bat     Build if needed, then start the server.

RUN ON WINDOWS (MSYS2 UCRT64)
1. Install MSYS2 and the UCRT64 GCC toolchain if not already installed.
2. Open the UCRT64 terminal in this folder (or ensure C:\msys64\ucrt64\bin is on PATH).
3. Run: gcc -O2 -Wall -Wextra -std=c11 server.c -o server.exe -lws2_32
4. Run: .\server.exe
5. Open http://localhost:8080 in Chrome or Edge.
   You can also double-click run.bat from Windows after GCC is installed.

RUN WITH DOCKER
1. Install Docker Desktop.
2. Open a terminal in this folder.
3. Run: docker build -t ml-hero-builder .
4. Run: docker run --rm -p 8080:8080 ml-hero-builder
5. Open http://localhost:8080.

DEPLOY ONLINE WITH RENDER
1. Create a GitHub repository and upload all files in this folder.
2. In Render, choose New + > Web Service and connect the repository.
3. Choose Docker as the runtime/environment.
4. Deploy. Render will provide a public HTTPS URL.
5. Open that URL on a tablet, phone, or laptop with internet access.

BACKEND ROUTES
- GET /health confirms that the C backend is running.
- POST /api/recommend with JSON {"path":[0,1,2]} calculates the five stats, strongest stat, star rank and tier in C.
- The frontend sends the selected three decision-tree choices to the C backend. The score calculation is no longer performed in browser JavaScript.

HERO SPLASH ART
The app loads each selected hero profile from the public MLBBDex API and searches the profile for splash/artwork image URLs. MLBBDex documents hero profiles as including images and artwork. The public API's underlying community data is attributed to the Mobile Legends Wiki. Images, hero names and trademarks remain the property of Moonton and other relevant rights holders. This is an unofficial educational/fan project and is not affiliated with Moonton. The image API depends on a third-party service and internet access; if an image is unavailable, the page displays a fallback card.

References:
https://mlbbdex.com/en/api-doc
https://www.mobilelegends.com/
