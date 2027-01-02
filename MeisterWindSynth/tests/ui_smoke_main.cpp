// No host or audio hardware needed; render and validate the editor off-screen.
int aeroHarmonicUiSmokeTest(const char* directory);
int main(int argc,char** argv){return aeroHarmonicUiSmokeTest(argc>1?argv[1]:"ui-preview");}
