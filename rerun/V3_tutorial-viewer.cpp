#include <iostream>
#include <fstream>
#include <cmath>
#include <iomanip>
#include <string>

// =====================================================================
// [RERUN] Settings of this run. Rebuild the project after any change;
// the settings in force are printed at start-up (lines "### build",
// "### run" and "### textures").
//   P1_OCCLUDED          1 = occluded scene: the images acquired during
//                            servoing are rendered from P1_TEXTURE_OCCLUDED
//                        0 = clean scene: they are rendered from P1_TEXTURE
//   P1_G_FIRST_ORDER     1 = structure measure (4.10)-(4.11), first-order
//                            kernels: Variant 3 as defined in Chapter 4
//                        0 = summed kernels: the ablation of Section 4.4.4
//   P1_TEXTURE           texture of the target (also gives the reference image)
//   P1_TEXTURE_OCCLUDED  copy of that texture carrying the occluder
//   P1_NITER             number of iterations (Section 4.6.3: 600)
// =====================================================================
#define P1_OCCLUDED 1
#define P1_G_FIRST_ORDER 1
#define P1_TEXTURE "./peppers.jpg"
#define P1_TEXTURE_OCCLUDED "./peppers_o_b.jpg"
#define P1_NITER 600
#include <visp3/core/vpDebug.h>
#include <visp3/core/vpConfig.h>
#include <visp3/core/vpImage.h>
#include <visp3/io/vpImageIo.h>
#include <visp3/core/vpImageTools.h>
#include <visp3/core/vpImageFilter.h>

#include <visp3/core/vpCameraParameters.h>
#include <visp3/core/vpTime.h>
#include <visp3/robot/vpSimulatorCamera.h>

#include <visp3/core/vpMath.h>
#include <visp3/core/vpHomogeneousMatrix.h>
#include <visp3/gui/vpDisplayGTK.h>
#include <visp3/gui/vpDisplayGDI.h>
#include <visp3/gui/vpDisplayOpenCV.h>
#include <visp3/gui/vpDisplayD3D.h>
#include <visp3/gui/vpDisplayX.h>


#include <visp3/visual_features/vpFeatureLuminance.h>
#include <visp3/io/vpParseArgv.h>
#include <visp3/core/vpPixelMeterConversion.h>
#include <visp3/core/vpRobust.h>

#include <visp3/robot/vpImageSimulator.h>
#include <stdlib.h>
#define  Z             1.3

#include <visp3/io/vpParseArgv.h>
#include <visp3/core/vpIoTools.h>
#include <visp3/gui/vpPlot.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>


#include <visp3/core/vpMatrix.h>


// List of allowed command line options
#define GETOPTARGS  "cdi:n:h"

void usage(const char *name, const char *badparam, std::string ipath, int niter);
bool getOptions(int argc, const char **argv, std::string &ipath,
	bool &click_allowed, bool &display, int &niter);

void usage(const char *name, const char *badparam, std::string ipath, int niter)
{
	fprintf(stdout, "\n\
    Tracking of Surf key-points.\n\
    \n\
    SYNOPSIS\n\
      %s [-i <input image path>] [-c] [-d] [-n <number of iterations>] [-h]\n", name);

	fprintf(stdout, "\n\
   97 OPTIONS:                                               Default\n\
   98   -i <input image path>                                %s\n\
   99      Set image input path.\n\
  100      From this path read \"ViSP-images/doisneau/doisneau.jpg\"\n\
  101      images. \n\
  102      Setting the VISP_INPUT_IMAGE_PATH environment\n\
  103      variable produces the same behaviour than using\n\
  104      this option.\n\
  105 \n\
  106   -c\n\
  107      Disable the mouse click. Useful to automaze the \n\
  108      execution of this program without humain intervention.\n\
  109 \n\
  110   -d \n\
  111      Turn off the display.\n\
  112 \n\
  113   -n %%d                                               %d\n\
  114      Number of iterations.\n\
  115 \n\
  116   -h\n\
  117      Print the help.\n",
		ipath.c_str(), niter);

	if (badparam)
		fprintf(stdout, "\nERROR: Bad parameter [%s]\n", badparam);
}
bool getOptions(int argc, const char **argv, std::string &ipath,
	bool &click_allowed, bool &display, int &niter)
{
	const char *optarg_;
	int   c;
	while ((c = vpParseArgv::parse(argc, argv, GETOPTARGS, &optarg_)) > 1) {

		switch (c) {
		case 'c': click_allowed = false; break;
		case 'd': display = false; break;
		case 'i': ipath = optarg_; break;
		case 'n': niter = atoi(optarg_); break;
		case 'h': usage(argv[0], NULL, ipath, niter); return false; break;

		default:
			usage(argv[0], optarg_, ipath, niter);
			return false; break;
		}
	}

	if ((c == 1) || (c == -1)) {
		// standalone param or error
		usage(argv[0], NULL, ipath, niter);
		std::cerr << "ERROR: " << std::endl;
		std::cerr << "  Bad argument " << optarg_ << std::endl << std::endl;
		return false;
	}

	return true;
}

void init();
void Hermite();
void Ihermite();
void Idhermite();
double dnFunction(int n, double x, double sigma);
void HermiteDerivKernels();
void computeHermiteNormalizedResidual(const vpColVector &error, vpColVector &structG, vpColVector &error_n);
void saveMaps(const vpColVector &w, const vpColVector &structG, int iterNum, const std::string &tag);
void init_visp_plot(vpPlot&);

int main(int argc, const char ** argv)
{
	try {
		std::string env_ipath;
		std::string opt_ipath;
		std::string ipath;
		std::string filename;
		bool opt_click_allowed = true;
		bool opt_display = true;
		int opt_niter = 400;

		// Get the visp-images-data package path or VISP_INPUT_IMAGE_PATH environment variable value
		env_ipath = vpIoTools::getViSPImagesDataPath();

		// Set the default input path
		if (!env_ipath.empty())
			ipath = env_ipath;

		// Read the command line options
		if (getOptions(argc, argv, opt_ipath, opt_click_allowed,
			opt_display, opt_niter) == false) {
			return (-1);
		}

		// Get the option values
		if (!opt_ipath.empty())
			ipath = opt_ipath;

		// Compare ipath and env_ipath. If they differ, we take into account
		// the input path comming from the command line option
		if (!opt_ipath.empty() && !env_ipath.empty()) {
			if (ipath != env_ipath) {
				std::cout << std::endl
					<< "WARNING: " << std::endl;
				std::cout << "  Since -i <visp image path=" << ipath << "> "
					<< "  is different from VISP_IMAGE_PATH=" << env_ipath << std::endl
					<< "  we skip the environment variable." << std::endl;
			}
		}

		// Test if an input path is set
		if (opt_ipath.empty() && env_ipath.empty()) {
			usage(argv[0], NULL, ipath, opt_niter);
			std::cerr << std::endl
				<< "ERROR:" << std::endl;
			std::cerr << "  Use -i <visp image path> option or set VISP_INPUT_IMAGE_PATH "
				<< std::endl
				<< "  environment variable to specify the location of the " << std::endl
				<< "  image path where test images are located." << std::endl << std::endl;
			exit(-1);
		}

		init();

		return 0;
	}
	catch (vpException e) {
		std::cout << "Catch an exception: " << e << std::endl;
		return 1;
	}
}

vpImage<unsigned char> I(240, 320, 0);
vpImage<unsigned char> Id(240, 320, 0);
vpImage<double> dIx;
vpImage<double> dIy;
vpImage<double> vvx(240, 320, 0); vpImage<double> vvy(240, 320, 0); vpImage<double> vvz(240, 320, 0); vpImage<double> vwx(240, 320, 0); vpImage<double> vwy(240, 320, 0); vpImage<double> vwz(240, 320, 0);
vpImage<double> w_a(240, 320, 0); vpImage<double> w_h(240, 320, 0); vpImage<double> w_v(240, 320, 0); vpImage<double> w_d(240, 320, 0);
vpImage<double> wvx_a(240, 320, 0); vpImage<double> wvx_h(240, 320, 0); vpImage<double> wvx_v(240, 320, 0); vpImage<double> wvx_d(240, 320, 0);
vpImage<double> wvy_a(240, 320, 0); vpImage<double> wvy_h(240, 320, 0); vpImage<double> wvy_v(240, 320, 0); vpImage<double> wvy_d(240, 320, 0);
vpImage<double> wvz_a(240, 320, 0); vpImage<double> wvz_h(240, 320, 0); vpImage<double> wvz_v(240, 320, 0); vpImage<double> wvz_d(240, 320, 0);
vpImage<double> wwx_a(240, 320, 0); vpImage<double> wwx_h(240, 320, 0); vpImage<double> wwx_v(240, 320, 0); vpImage<double> wwx_d(240, 320, 0);
vpImage<double> wwy_a(240, 320, 0); vpImage<double> wwy_h(240, 320, 0); vpImage<double> wwy_v(240, 320, 0); vpImage<double> wwy_d(240, 320, 0);
vpImage<double> wwz_a(240, 320, 0); vpImage<double> wwz_h(240, 320, 0); vpImage<double> wwz_v(240, 320, 0); vpImage<double> wwz_d(240, 320, 0);
vpImage<double> ddIx;
vpImage<double> ddIy;
vpImage<double> dvvx(240, 320, 0); vpImage<double> dvvy(240, 320, 0); vpImage<double> dvvz(240, 320, 0); vpImage<double> dvwx(240, 320, 0); vpImage<double> dvwy(240, 320, 0); vpImage<double> dvwz(240, 320, 0);
vpImage<double> dw_a(240, 320, 0); vpImage<double> dw_h(240, 320, 0); vpImage<double> dw_v(240, 320, 0); vpImage<double> dw_d(240, 320, 0);
vpImage<double> dwvx_a(240, 320, 0); vpImage<double> dwvx_h(240, 320, 0); vpImage<double> dwvx_v(240, 320, 0); vpImage<double> dwvx_d(240, 320, 0);
vpImage<double> dwvy_a(240, 320, 0); vpImage<double> dwvy_h(240, 320, 0); vpImage<double> dwvy_v(240, 320, 0); vpImage<double> dwvy_d(240, 320, 0);
vpImage<double> dwvz_a(240, 320, 0); vpImage<double> dwvz_h(240, 320, 0); vpImage<double> dwvz_v(240, 320, 0); vpImage<double> dwvz_d(240, 320, 0);
vpImage<double> dwwx_a(240, 320, 0); vpImage<double> dwwx_h(240, 320, 0); vpImage<double> dwwx_v(240, 320, 0); vpImage<double> dwwx_d(240, 320, 0);
vpImage<double> dwwy_a(240, 320, 0); vpImage<double> dwwy_h(240, 320, 0); vpImage<double> dwwy_v(240, 320, 0); vpImage<double> dwwy_d(240, 320, 0);
vpImage<double> dwwz_a(240, 320, 0); vpImage<double> dwwz_h(240, 320, 0); vpImage<double> dwwz_v(240, 320, 0); vpImage<double> dwwz_d(240, 320, 0);




vpImage<double> g10_2(240, 320, 0); vpImage<double> g01_2(240, 320, 0);
vpImage<double> g10_3(240, 320, 0); vpImage<double> g01_3(240, 320, 0);
vpImage<double> g10_4(240, 320, 0); vpImage<double> g01_4(240, 320, 0);



unsigned int bord = 10;
vpCameraParameters cam(870, 870, 160, 120);
double px = cam.get_px();
double py = cam.get_py();
int n_max=4; 
int m_max=4;
int kersize = 9;
double sigma1 = 0.5;
double sigma2 = 1.1;
double sigma3 = 1.8;
double sigma4 = 2.8;

vpMatrix Dnm1(kersize, kersize); vpMatrix Dnm2(kersize, kersize); vpMatrix Dnm3(kersize, kersize); vpMatrix Dnm4(kersize, kersize);

vpMatrix G10s2(kersize, kersize), G01s2(kersize, kersize);
vpMatrix G10s3(kersize, kersize), G01s3(kersize, kersize);
vpMatrix G10s4(kersize, kersize), G01s4(kersize, kersize);

double gaussianFactor, normalization;


using namespace std;

void init()
{
	

	bool opt_click_allowed = true;
	bool opt_display = true;
	int opt_niter = P1_NITER + 1;  // [RERUN] the loop below runs P1_NITER iterations
	vpImage<unsigned char> Itexture;
	vpImage<unsigned char> Itextured;
	vpImageIo::read(Itexture, P1_TEXTURE);            // [RERUN] see the settings at the top
	vpImageIo::read(Itextured, P1_TEXTURE_OCCLUDED);  // [RERUN] see the settings at the top
	
	vpColVector X[4];
	for (int i = 0; i < 4; i++) X[i].resize(3);
	// Top left corner     // Top right corner  // Bottom right corner  //Bottom left corner
	X[0][0] = -0.3;        X[1][0] = 0.3;         X[2][0] = 0.3;        X[3][0] = -0.3;
	X[0][1] = -0.215;      X[1][1] = -0.215;      X[2][1] = 0.215;      X[3][1] = 0.215;
	X[0][2] = 0;           X[1][2] = 0;           X[2][2] = 0;          X[3][2] = 0;

	vpImageSimulator sim;

	sim.setInterpolationType(vpImageSimulator::BILINEAR_INTERPOLATION);
	sim.init(Itexture, X);

	vpPlot ViSP_plot;
	init_visp_plot(ViSP_plot);

	// [RERUN] Identify the run: build time, source file, variant and settings
	const std::string p1Tag = std::string(P1_G_FIRST_ORDER ? "v3fo" : "v3sum") + (P1_OCCLUDED ? "_occ" : "_clean");
	std::cout << "### build " << __DATE__ << " " << __TIME__ << "   file " << __FILE__ << std::endl;
	std::cout << "### run " << p1Tag << ":  Variant 3 (Hermite-informed weighting), G = "
		<< (P1_G_FIRST_ORDER ? "first-order (4.10)-(4.11)" : "summed kernels (Section 4.4.4)")
		<< ", scene " << (P1_OCCLUDED ? "occluded" : "clean") << ", " << P1_NITER << " iterations" << std::endl;
	std::cout << "### textures: " << P1_TEXTURE << " (reference image)   "
		<< (P1_OCCLUDED ? P1_TEXTURE_OCCLUDED : P1_TEXTURE) << " (images during servoing)" << std::endl;
	Hermite();
	HermiteDerivKernels();
	//std::cin.get();
	// ----------------------------------------------------------
	// Create the framegraber (here a simulated image)

	//camera desired position
	vpHomogeneousMatrix cdMo;
	
	//cdMo[2][3] = 1;
	cdMo[2][3] = 1.3;
	
	//set the robot at the desired position
	sim.setCameraPosition(cdMo);
	sim.getImage(I, cam);  // and aquire the image Id
	Id = I;

	Idhermite();

	// display the image
	#if defined VISP_HAVE_X11
	vpDisplayX d;
	#elif defined VISP_HAVE_GDI
	vpDisplayGDI d;
	#elif defined VISP_HAVE_GTK
	vpDisplayGTK d;
	#elif defined VISP_HAVE_OPENCV
	vpDisplayOpenCV d;
	#endif

	#if defined(VISP_HAVE_X11) || defined(VISP_HAVE_GDI) || defined(VISP_HAVE_GTK) || defined(VISP_HAVE_OPENCV) 
	if (opt_display) {
		d.init(I, 20, 10, "Photometric visual servoing : s");
		vpDisplay::display(I);
		vpDisplay::flush(I);
		d.init(Id, 60, 30, "Photometric visual servoing : s*");
		vpDisplay::display(Id);
		vpDisplay::flush(Id);
		
	}

	if (opt_display && opt_click_allowed) {
		std::cout << "Click in the image to continue..." << std::endl;
		vpDisplay::getClick(I);
	}
	#endif

	// display the image

	// ----------------------------------------------------------
	// position the robot at the initial position
	// ----------------------------------------------------------


	vpHomogeneousMatrix cMo;
	cMo.buildFrom(0.04, -0.04, 1.10, vpMath::rad(12), vpMath::rad(-12), vpMath::rad(6));

	
	///cMo.buildFrom(0.38, -0.33, 3.7, vpMath::rad(27), vpMath::rad(-36), vpMath::rad(14));
     //peppe//
	//cMo.buildFrom(-0.32, -0.28, 6.5, vpMath::rad(29), vpMath::rad(-32), vpMath::rad(24));
	//cMo.buildFrom(-3.32 ,- 2.28, 6.5, vpMath::rad(29), vpMath::rad(-32), vpMath::rad(24));

	//partial occulation
	//cMo.buildFrom(0.02, -0.02, 1.36, vpMath::rad(2), vpMath::rad(-2), vpMath::rad(1));

	//cMo.buildFrom(0.27, -0.25, 3.20, vpMath::rad(31), vpMath::rad(-28), vpMath::rad(6));
	//cMo.buildFrom(-0.24, 0.26, 3.18, vpMath::rad(-29), vpMath::rad(30), vpMath::rad(-7));
	//cMo.buildFrom(0.25, 0.28, 3.22, vpMath::rad(34), vpMath::rad(-30), vpMath::rad(5));
	//cMo.buildFrom(-0.26, -0.22, 3.15, vpMath::rad(36), vpMath::rad(27), vpMath::rad(-6));
	//cMo.buildFrom(0.29, -0.23, 3.19, vpMath::rad(-33), vpMath::rad(-29), vpMath::rad(9));
	//cMo.buildFrom(-0.28, 0.25, 3.20, vpMath::rad(32), vpMath::rad(30), vpMath::rad(-4));
	//cMo.buildFrom(0.30, 0.22, 3.21, vpMath::rad(35), vpMath::rad(-32), vpMath::rad(8));
	//cMo.buildFrom(-0.25, -0.28, 3.16, vpMath::rad(-34), vpMath::rad(31), vpMath::rad(-9));
	//cMo.buildFrom(0.23, -0.30, 3.17, vpMath::rad(33), vpMath::rad(-31), vpMath::rad(6));
	///cMo.buildFrom(-0.29, 0.27, 3.18, vpMath::rad(36), vpMath::rad(30), vpMath::rad(-7));






	vpHomogeneousMatrix wMo; // Set to identity
	vpHomogeneousMatrix wMc; // Camera position in the world frame
	
	//set the robot at the desired position
	sim.init(P1_OCCLUDED ? Itextured : Itexture, X);  // [RERUN] occluded or clean scene
	sim.setCameraPosition(cMo);
	I = 0;
	sim.getImage(I, cam);  // and aquire the image Id

	Ihermite();

	vpImageFilter::filter(I, g10_2, G10s2); vpImageFilter::filter(I, g01_2, G01s2);
	vpImageFilter::filter(I, g10_3, G10s3); vpImageFilter::filter(I, g01_3, G01s3);
	vpImageFilter::filter(I, g10_4, G10s4); vpImageFilter::filter(I, g01_4, G01s4);

	#if defined(VISP_HAVE_X11) || defined(VISP_HAVE_GDI) || defined(VISP_HAVE_GTK) 
	if (opt_display) {
		vpDisplay::display(I);
		vpDisplay::flush(I);
	}
	if (opt_display && opt_click_allowed) {
		std::cout << "Click in the image to continue..." << std::endl;
		vpDisplay::getClick(I);
	}
	#endif  

	vpImage<unsigned char> Idiff;
	Idiff = I;

	vpImageTools::imageDifference(I, Id, Idiff);

	// Affiche de l'image de difference
	#if defined VISP_HAVE_X11
	vpDisplayX d1;
	#elif defined VISP_HAVE_GDI
	vpDisplayGDI d1;
	#elif defined VISP_HAVE_GTK
	vpDisplayGTK d1;
	#endif
	#if defined(VISP_HAVE_X11) || defined(VISP_HAVE_GDI) || defined(VISP_HAVE_GTK) 
	if (opt_display) {
		d1.init(Idiff, 40 + (int)I.getWidth(), 10, "photometric visual servoing : s-s* ");
		vpDisplay::display(Idiff);
		vpDisplay::flush(Idiff);
	}
	#endif
	// create the robot (here a simulated free flying camera)
	vpSimulatorCamera robot;
	robot.setSamplingTime(0.04);
	wMc = wMo * cMo.inverse();
	robot.setPosition(wMc);

	// ------------------------------------------------------
	// Visual feature, interaction matrix, error
	// s, Ls, Lsd, Lt, Lp, etc
	// ------------------------------------------------------

	// current visual feature built from the image
	// (actually, this is the image...)
	vpFeatureLuminance sI;
	sI.init(I.getHeight(), I.getWidth(), Z);
	sI.setCameraParameters(cam);
	sI.buildFrom(I,
		w_a, w_h, w_v, w_d,
		wvx_a, wvx_h, wvx_v, wvx_d,
		wvy_a, wvy_h, wvy_v, wvy_d,
		wvz_a, wvz_h, wvz_v, wvz_d,
		wwx_a, wwx_h, wwx_v, wwx_d,
		wwy_a, wwy_h, wwy_v, wwy_d,
		wwz_a, wwz_h, wwz_v, wwz_d);

	// desired visual feature built from the image
	vpFeatureLuminance sId;
	sId.init(I.getHeight(), I.getWidth(), Z);
	sId.setCameraParameters(cam);
	sId.buildFrom(Id,
		dw_a, dw_h, dw_v, dw_d,
		dwvx_a, dwvx_h, dwvx_v, dwvx_d,
		dwvy_a, dwvy_h, dwvy_v, dwvy_d,
		dwvz_a, dwvz_h, dwvz_v, dwvz_d,
		dwwx_a, dwwx_h, dwwx_v, dwwx_d,
		dwwy_a, dwwy_h, dwwy_v, dwwy_d,
		dwwz_a, dwwz_h, dwwz_v, dwwz_d);

	// Matrice d'interaction, Hessien, erreur,...
	vpMatrix Lsd;   // matrice d'interaction a la position desiree
	vpMatrix Hsd;  // hessien a la position desiree
	vpMatrix H; // Hessien utilise pour le levenberg-Marquartd
	vpColVector error; // Erreur I-I*
	vpColVector errorI;
	errorI.resize(76800);

	// Robust M-estimation (Tukey) to down-weight occluded/outlier pixels
	vpRobust robust;
	vpColVector w;      // per-pixel robust weight, 1 = inlier, ~0 = outlier
	vpMatrix Lp;        // weighted interaction matrix: Lp = diag(w) * Lsd
	vpColVector error_p; // weighted error: error_p = diag(w) * error

	// Hermite-informed heteroscedastic normalization applied before the
	// M-estimator (see computeHermiteNormalizedResidual() below): the raw
	// residual is rescaled by local multi-scale structure energy so the
	// robust weighting is structure-aware instead of using one global scale.
	vpColVector error_n; // Hermite-normalized residual, fed to MEstimator() only
	vpColVector structG; // per-pixel local structure energy from w_h/w_v/w_d

	// Compute the interaction matrix
	// link the variation of image intensity to camera motion

	// here it is computed at the desired position
	sI.interaction(Lsd);

	// Compute the Hessian H = L^TL
	Hsd = Lsd.AtA();

	// Compute the Hessian diagonal for the Levenberg-Marquartd
	// optimization process
	unsigned int n = 6;
	vpMatrix diagHsd(n, n);
	diagHsd.eye(n);
	for (unsigned int i = 0; i < n; i++) diagHsd[i][i] = Hsd[i][i];

	// ------------------------------------------------------
	// Control law
	double lambda; //gain
	vpColVector e;
	vpColVector v; // camera velocity send to the robot

				   // ----------------------------------------------------------
				   // Minimisation

	double mu;  // mu = 0 : Gauss Newton ; mu != 0  : LM
	double lambdaGN;

	mu = 0.01;
	lambda = 30;
	lambdaGN = 30;

	// set a velocity control mode
	robot.setRobotState(vpRobot::STATE_VELOCITY_CONTROL);

	// ----------------------------------------------------------
	int iter = 1;
	int iterGN = 80; // swicth to Gauss Newton after iterGN iterations

	double normeError = 0;
	double normeErrorI = 0;
	double Ne = 0;

	vpPoseVector currentpose;
	vpPoseVector desiredpose;
	vpPoseVector errorpose;
	vpPoseVector err;
	double total_iteration_time = 0;

	// [RERUN] One line per iteration: feature and intensity errors, gain, damping,
	// commanded velocity and pose error (Figures 4.3-4.9, Tables 4.1-4.2)
	std::ofstream p1Log(("log_" + p1Tag + ".csv").c_str());
	p1Log << "iter,e2,eI2,lambda,mu,vx,vy,vz,wx,wy,wz,dtx_m,dty_m,dtz_m,dthux_rad,dthuy_rad,dthuz_rad" << std::endl;
	p1Log << std::setprecision(12);

	do {
		double t_start_iter = vpTime::measureTimeMs();
		  std::cout << "--------------------------------------------" << iter++ << std::endl;

		//  Acquire the new image
		sim.setCameraPosition(cMo);
		I = 0;
		sim.getImage(I, cam);

		Ihermite();

		vpImageFilter::filter(I, g10_2, G10s2); vpImageFilter::filter(I, g01_2, G01s2);
		vpImageFilter::filter(I, g10_3, G10s3); vpImageFilter::filter(I, g01_3, G01s3);
		vpImageFilter::filter(I, g10_4, G10s4); vpImageFilter::filter(I, g01_4, G01s4);

		#if defined(VISP_HAVE_X11) || defined(VISP_HAVE_GDI) || defined(VISP_HAVE_GTK) 
		if (opt_display) {
			vpDisplay::display(I);
			vpDisplay::flush(I);
		}
		#endif
		vpImageTools::imageDifference(I, Id, Idiff);
		// [FIG] Images for Figures 4.2 and 4.6 and the occluder count (C2): the
		// current image I and the image error Idiff, as displayed, at iterations 1
		// and P1_NITER; the desired image I* once.
		if (iter == 2 || iter == P1_NITER + 1) {
			const std::string figSfx = "_" + p1Tag + "_" + std::to_string(iter - 1) + ".pgm";
			vpImageIo::write(I, "img" + figSfx);
			vpImageIo::write(Idiff, "idiff" + figSfx);
			if (iter == 2) vpImageIo::write(Id, "imgd_" + p1Tag + ".pgm");
		}
		#if defined(VISP_HAVE_X11) || defined(VISP_HAVE_GDI) || defined(VISP_HAVE_GTK) 
		if (opt_display) {
			vpDisplay::display(Idiff);
			vpDisplay::flush(Idiff);
		}
		#endif


		// Compute current visual feature
		sI.buildFrom(I,
			w_a, w_h, w_v, w_d,
			wvx_a, wvx_h, wvx_v, wvx_d,
			wvy_a, wvy_h, wvy_v, wvy_d,
			wvz_a, wvz_h, wvz_v, wvz_d,
			wwx_a, wwx_h, wwx_v, wwx_d,
			wwy_a, wwy_h, wwy_v, wwy_d,
			wwz_a, wwz_h, wwz_v, wwz_d);

		// compute current error
		sI.error(sId, error);
		int k = 0;
		for (unsigned int i = 0; i<240; i++)
		{
			for (unsigned int j = 0; j<320; j++)
			{
				errorI[k] = Id[i][j] - I[i][j];
				k++;
			}
		}

		normeError = (error.sumSquare());
		normeErrorI = (errorI.sumSquare());
		std::cout << "|e| " << normeError << std::endl;

		// double t = vpTime::measureTimeMs() ;

		// ---------- Levenberg Marquardt method --------------

		if (iter == 2)
		{
			Ne = normeErrorI;
		}

		sI.interaction(Lsd);
		

		// Robust re-weighting: compute a Tukey M-estimator weight per pixel,
		// then apply it to both the interaction matrix and the error so
		// outliers (occlusions, specularities) are down-weighted in the
		// normal equations, following Collewet & Marchand, "Photometric
		// visual servoing", IEEE T-RO 2011. The residual fed to the
		// M-estimator is first Hermite-normalized (see
		// computeHermiteNormalizedResidual()) so the robust threshold is
		// structure-aware instead of using one global image-wide scale.
		computeHermiteNormalizedResidual(error, structG, error_n);
		if (iter == 2) {
			const unsigned int nbIn = (I.getHeight() - 2 * bord) * (I.getWidth() - 2 * bord);
			std::cout << "### dim(error)  = " << error.getRows()
				<< "   nbIn = " << nbIn
				<< "   nbCh = " << (error.getRows() / nbIn) << std::endl;
			std::cout << "### gate active = "
				<< ((structG.getRows() == nbIn) ? "YES" : "NO") << std::endl;
			std::cout << "### |e| raw = " << error.sumSquare()
				<< "   |e| normalized = " << error_n.sumSquare() << std::endl;
			// [P1] Point 1, steps 1-3: sizes of L_R and e_I, then the layout of e,
			// found by comparing every row with the Hermite maps it should hold
			std::cout << "### L_R = " << Lsd.getRows() << " x " << Lsd.getCols()
				<< "   dim(errorI) = " << errorI.getRows() << std::endl;
			if (error.getRows() == 4 * nbIn) {
				const unsigned int wIn = I.getWidth() - 2 * bord;
				vpImage<double> *W[4] = { &w_a, &w_h, &w_v, &w_d };
				vpImage<double> *dW[4] = { &dw_a, &dw_h, &dw_v, &dw_d };
				double devS = 0.0, devP = 0.0, refMax = 0.0;
				for (unsigned int c = 0; c < 4; c++) {
					for (unsigned int k = 0; k < nbIn; k++) {
						const unsigned int i = bord + k / wIn, j = bord + k % wIn;
						const double r = (*W[c])[i][j] - (*dW[c])[i][j];
						const double eS = error[c * nbIn + k], eP = error[4 * k + c];
						double dS = std::fabs(eS - r), dP = std::fabs(eP - r);  // either sign of e = s - s*
						if (std::fabs(eS + r) < dS) dS = std::fabs(eS + r);
						if (std::fabs(eP + r) < dP) dP = std::fabs(eP + r);
						if (dS > devS) devS = dS;
						if (dP > devP) devP = dP;
						if (std::fabs(r) > refMax) refMax = std::fabs(r);
					}
				}
				std::cout << "### layout: max dev scale-major = " << devS
					<< "   position-major = " << devP
					<< "   (max |s - s*| = " << refMax << ")" << std::endl;
			}
		}

		w.resize(error.getRows());
		w = 1;
		robust.MEstimator(vpRobust::TUKEY, error_n, w);

		if (iter == 2 || iter == P1_NITER + 1) { saveMaps(w, structG, iter - 1, p1Tag); }

		// [P1] Weight statistics behind Table 4.3 and Figure 4.10, at iterations 1 and 600:
		// over the P rows of e, and over the N positions with the four scale weights
		// averaged as saveMaps() averages them
		if (iter == 2 || iter == P1_NITER + 1) {
			const unsigned int nbIn = (I.getHeight() - 2 * bord) * (I.getWidth() - 2 * bord);
			const unsigned int nbCh = w.getRows() / nbIn;
			double sP[4] = { 0, 0, 0, 0 }, sN[4] = { 0, 0, 0, 0 };  // mean, <=0.01, <0.25, >=0.99
			for (unsigned int r = 0; r < w.getRows(); r++) {
				sP[0] += w[r]; sP[1] += (w[r] <= 0.01); sP[2] += (w[r] < 0.25); sP[3] += (w[r] >= 0.99);
			}
			for (unsigned int k = 0; k < nbIn; k++) {
				double m = 0.0;
				for (unsigned int c = 0; c < nbCh; c++) m += w[c * nbIn + k];
				m /= nbCh;
				sN[0] += m; sN[1] += (m <= 0.01); sN[2] += (m < 0.25); sN[3] += (m >= 0.99);
			}
			const double nP = w.getRows(), nN = nbIn;
			std::cout << "### it " << iter - 1 << "  over P = " << w.getRows() << ":  mean " << sP[0] / nP
				<< "   <=0.01 " << 100 * sP[1] / nP << "%   <0.25 " << 100 * sP[2] / nP
				<< "%   >=0.99 " << 100 * sP[3] / nP << "%" << std::endl;
			std::cout << "### it " << iter - 1 << "  over N = " << nbIn << ":  mean " << sN[0] / nN
				<< "   <=0.01 " << 100 * sN[1] / nN << "%   <0.25 " << 100 * sN[2] / nN
				<< "%   >=0.99 " << 100 * sN[3] / nN << "%" << std::endl;
		}

		Lp.resize(Lsd.getRows(), Lsd.getCols());
		error_p.resize(error.getRows());
		for (unsigned int i = 0; i < error.getRows(); i++) {
			for (unsigned int j = 0; j < Lsd.getCols(); j++)
				Lp[i][j] = w[i] * Lsd[i][j];
			error_p[i] = w[i] * error[i];
		}

		Hsd = Lp.AtA();
		diagHsd.eye(n);
		for (unsigned int i = 0; i < n; i++) diagHsd[i][i] = Hsd[i][i];

		lambda = pow(10, (log10(normeErrorI) - 0.8*log10(Ne)));
		mu = pow(10, (5 * log10(normeErrorI) - 5.2*log10(Ne)));
		//mu = pow(10, (5 * log10(normeErrorI) - 48));

		{
			/*if (iter > iterGN)
			{
			mu = 0.0001;
			lambda = lambdaGN;
			}*/

			std::cout << "lambda   =    " << lambda << std::endl;
			std::cout << "mu       =    " << mu << std::endl;
			std::cout << "Ne       =    " << (5.23*log10(Ne)) << std::endl;
			//std::cin.get();

			// Compute the levenberg Marquartd term
			{
				// Fixed identity floor keeps the damped Hessian invertible even
				// if robust rejection zeroes a diagonal entry of Hsd (the LM
				// damping scales with diag(Hsd), so it would vanish there too).
				double meanDiag = 0.0;
				for (unsigned int i = 0; i < n; i++) meanDiag += diagHsd[i][i];
				meanDiag /= n;
				double muFloor = 1e-6 * meanDiag;
				if (muFloor < 1e-12) muFloor = 1e-12;
				vpMatrix Ifloor(n, n); Ifloor.eye(n);

				H = ((mu * diagHsd) + Hsd + muFloor * Ifloor).inverseByLU();
			}
			//  compute the control law
			e = H * Lp.t() * error_p;

			v = -lambda*e;
		}

		std::cout << "lambda = " << lambda << "  mu = " << mu;
		std::cout << " |Tc| = " << sqrt(v.sumSquare()) << std::endl;

		// send the robot velocity
		robot.setVelocity(vpRobot::CAMERA_FRAME, v);
		wMc = robot.getPosition();
		cMo = wMc.inverse() * wMo;
		currentpose.buildFrom(cMo);
		desiredpose.buildFrom(cdMo);
		err[0] = normeError; err[1] = normeError; err[2] = normeError; err[3] = normeError; err[4] = normeError; err[5] = normeError;

		for (unsigned int i = 0; i < 6; i++)
		{
			errorpose[i] = currentpose[i] - desiredpose[i];
			std::cout << errorpose[i];
			std::cout << std::endl;

		}

		// [RERUN] Log this iteration
		p1Log << (iter - 1) << ',' << normeError << ',' << normeErrorI << ',' << lambda << ',' << mu;
		for (unsigned int c = 0; c < 6; c++) p1Log << ',' << v[c];
		for (unsigned int c = 0; c < 6; c++) p1Log << ',' << errorpose[c];
		p1Log << std::endl;

		// [RERUN] Pose error at the last iteration, in the units of Tables 4.1 and 4.2
		if (iter - 1 == P1_NITER) {
			const double r2d = 180.0 / M_PI;
			const double nT = std::sqrt(errorpose[0] * errorpose[0] + errorpose[1] * errorpose[1] + errorpose[2] * errorpose[2]);
			const double nW = std::sqrt(errorpose[3] * errorpose[3] + errorpose[4] * errorpose[4] + errorpose[5] * errorpose[5]);
			std::cout << "### it " << (iter - 1) << "  dT (mm) = " << 1000 * errorpose[0] << "  " << 1000 * errorpose[1]
				<< "  " << 1000 * errorpose[2] << "   dw (deg) = " << r2d * errorpose[3] << "  " << r2d * errorpose[4]
				<< "  " << r2d * errorpose[5] << std::endl;
			std::cout << "### it " << (iter - 1) << "  |dT| = " << 1000 * nT << " mm (" << 1e6 * nT << " um)   |dw| = "
				<< r2d * nW << " deg   |e|^2 = " << normeError << "   lambda = " << lambda << "   mu = " << mu
				<< "   |v| = " << std::sqrt(v.sumSquare()) << std::endl;
		}

		
		//std::cin.get();
		ViSP_plot.plot(0, (iter), v);
		ViSP_plot.plot(1, (iter) , errorpose);
		ViSP_plot.plot(2, (iter) , err);
		//if (iter == 200 || normeError < 10000) { std::cin.get(); }
		
		double t_iter = vpTime::measureTimeMs()- t_start_iter;
		double average_time_ms = total_iteration_time / (iter - 1);
		total_iteration_time += t_iter;
		std::cout << "cumulative time at iteration " << (iter - 1) <<": "<< total_iteration_time<< "ms"<< std::endl;
		std::cout << "average time per iterations: " << average_time_ms <<"ms"<< std::endl;
	} while (normeError > 10000 && iter < opt_niter);

	v = 0;
	robot.setVelocity(vpRobot::CAMERA_FRAME, v);

	// [RERUN] Close the log and keep the windows open for screenshots of the plots
	p1Log.close();
	std::cout << "### run " << p1Tag << " finished after " << (iter - 1) << " iterations; log written to log_"
		<< p1Tag << ".csv" << std::endl;
	std::cout << "Press Enter to close the windows." << std::endl;
	std::cin.get();

	



}


double hermitePolynomial(int n, double x) {
	if (n == 0) return 1.0;  // Base case: H_0(x) = 1
	if (n == 1) return 2 * x;  // Base case: H_1(x) = 2x
					   // Recursive formula: H_n(x) = 2x * H_(n-1)(x) - 2(n-1) * H_(n-2)(x)
	return 2 * x * hermitePolynomial(n - 1, x) - 2 * (n - 1) * hermitePolynomial(n - 2, x);
}
double dnFunction(int n, double x, double sigma) {
	double normalizedX = x / sigma;
	double prefactor = (std::pow(-1, n)) / (std::sqrt(std::pow(2, n) * std::tgamma(n + 1) * std::sqrt(M_PI) * sigma));
	double hermiteValue = hermitePolynomial(n, normalizedX);
	double exponential = std::exp( -(normalizedX * normalizedX) / 2.0);
	return prefactor * hermiteValue * exponential;
}
void Hermite(){

// Function to compute the 2D Hermite filter
	Dnm1 = 0; Dnm2 = 0; Dnm3 = 0; Dnm4 = 0;

	for (int i = 0; i < kersize; i++) {
		for (int j = 0; j < kersize; j++) {
			// Compute x and y based on kernel size
			double x = j - ((kersize - 1) / 2.0);
			double y = ((kersize - 1) / 2.0) - i;

			// Sum the contributions from all Hermite polynomial combinations
			for (int n = 0; n <= n_max; ++n) {
				for (int m = 0; m <= m_max; ++m) {
					Dnm1[i][j] += dnFunction(n, x, sigma1) * dnFunction(m, y, sigma1);
					Dnm2[i][j] += dnFunction(n, x, sigma2) * dnFunction(m, y, sigma2);
					Dnm3[i][j] += dnFunction(n, x, sigma3) * dnFunction(m, y, sigma3);
					Dnm4[i][j] += dnFunction(n, x, sigma4) * dnFunction(m, y, sigma4);
				}
			}
		}
	}
}

void Ihermite()
{
	dIx = 0;
	dIy = 0;

	vpImageFilter::getGradX(I, dIx);
	vpImageFilter::getGradY(I, dIy);

	for (unsigned int i = bord; i < I.getHeight(); i++) {
		for (unsigned int j = bord; j < I.getWidth(); j++)
		{
			dIx[i][j] = px * dIx[i][j];
			dIy[i][j] = py * dIy[i][j];
		}
	}

	for (unsigned int i = bord; i < I.getHeight() - bord; i++)
	{
		for (unsigned int j = bord; j < I.getWidth() - bord; j++)
		{
			double x = 0, y = 0;
			vpPixelMeterConversion::convertPoint(cam, j, i, x, y);  // [RERUN] (u, v) = (column j, row i)

			vvx[i][j] = (dIx.getValue(i, j)) * (1 / Z);
			vvy[i][j] = (dIy.getValue(i, j)) * (1 / Z);
			vvz[i][j] = (-x * (dIx.getValue(i, j)) - y * (dIy.getValue(i, j))) * (1 / Z);
			vwx[i][j] = -x * y * (dIx.getValue(i, j)) - (1 + y * y) * (dIy.getValue(i, j));
			vwy[i][j] = x * y * (dIy.getValue(i, j)) + (1 + x * x) * (dIx.getValue(i, j));
			vwz[i][j] = x * (dIy.getValue(i, j)) - y * (dIx.getValue(i, j));
		}
	}

	vpImageFilter::filter(I, w_a, Dnm1); vpImageFilter::filter(I, w_h, Dnm2); vpImageFilter::filter(I, w_v, Dnm3); vpImageFilter::filter(I, w_d, Dnm4);
	vpImageFilter::filter(vvx, wvx_a, Dnm1); vpImageFilter::filter(vvx, wvx_h, Dnm2); vpImageFilter::filter(vvx, wvx_v, Dnm3); vpImageFilter::filter(vvx, wvx_d, Dnm4);
	vpImageFilter::filter(vvy, wvy_a, Dnm1); vpImageFilter::filter(vvy, wvy_h, Dnm2); vpImageFilter::filter(vvy, wvy_v, Dnm3); vpImageFilter::filter(vvy, wvy_d, Dnm4);
	vpImageFilter::filter(vvz, wvz_a, Dnm1); vpImageFilter::filter(vvz, wvz_h, Dnm2); vpImageFilter::filter(vvz, wvz_v, Dnm3); vpImageFilter::filter(vvz, wvz_d, Dnm4);
	vpImageFilter::filter(vwx, wwx_a, Dnm1); vpImageFilter::filter(vwx, wwx_h, Dnm2); vpImageFilter::filter(vwx, wwx_v, Dnm3); vpImageFilter::filter(vwx, wwx_d, Dnm4);
	vpImageFilter::filter(vwy, wwy_a, Dnm1); vpImageFilter::filter(vwy, wwy_h, Dnm2); vpImageFilter::filter(vwy, wwy_v, Dnm3); vpImageFilter::filter(vwy, wwy_d, Dnm4);
	vpImageFilter::filter(vwz, wwz_a, Dnm1); vpImageFilter::filter(vwz, wwz_h, Dnm2); vpImageFilter::filter(vwz, wwz_v, Dnm3); vpImageFilter::filter(vwz, wwz_d, Dnm4);
}

void Idhermite() {
	ddIx = 0;
	ddIy = 0;

	vpImageFilter::getGradX(Id, ddIx);
	vpImageFilter::getGradY(Id, ddIy);

	for (unsigned int i = bord; i < I.getHeight(); i++) {
		for (unsigned int j = bord; j < I.getWidth(); j++)
		{
			ddIx[i][j] = px * ddIx[i][j];
			ddIy[i][j] = py * ddIy[i][j];
		}
	}

	for (unsigned int i = bord; i < I.getHeight() - bord; i++)
	{
		for (unsigned int j = bord; j < I.getWidth() - bord; j++)
		{
			double x = 0, y = 0;
			vpPixelMeterConversion::convertPoint(cam, j, i, x, y);  // [RERUN] (u, v) = (column j, row i)

			dvvx[i][j] = (ddIx.getValue(i, j)) * (1 / Z);
			dvvy[i][j] = (ddIy.getValue(i, j)) * (1 / Z);
			dvvz[i][j] = (-x * (ddIx.getValue(i, j)) - y * (ddIy.getValue(i, j))) * (1 / Z);
			dvwx[i][j] = -x * y * (ddIx.getValue(i, j)) - (1 + y * y) * (ddIy.getValue(i, j));
			dvwy[i][j] = x * y * (ddIy.getValue(i, j)) + (1 + x * x) * (ddIx.getValue(i, j));
			dvwz[i][j] = x * (ddIy.getValue(i, j)) - y * (ddIx.getValue(i, j));
		}
	}

	vpImageFilter::filter(Id, dw_a, Dnm1); vpImageFilter::filter(Id, dw_h, Dnm2); vpImageFilter::filter(Id, dw_v, Dnm3); vpImageFilter::filter(Id, dw_d, Dnm4);
	vpImageFilter::filter(dvvx, dwvx_a, Dnm1); vpImageFilter::filter(dvvx, dwvx_h, Dnm2); vpImageFilter::filter(dvvx, dwvx_v, Dnm3); vpImageFilter::filter(dvvx, dwvx_d, Dnm4);
	vpImageFilter::filter(dvvy, dwvy_a, Dnm1); vpImageFilter::filter(dvvy, dwvy_h, Dnm2); vpImageFilter::filter(dvvy, dwvy_v, Dnm3); vpImageFilter::filter(dvvy, dwvy_d, Dnm4);
	vpImageFilter::filter(dvvz, dwvz_a, Dnm1); vpImageFilter::filter(dvvz, dwvz_h, Dnm2); vpImageFilter::filter(dvvz, dwvz_v, Dnm3); vpImageFilter::filter(dvvz, dwvz_d, Dnm4);
	vpImageFilter::filter(dvwx, dwwx_a, Dnm1); vpImageFilter::filter(dvwx, dwwx_h, Dnm2); vpImageFilter::filter(dvwx, dwwx_v, Dnm3); vpImageFilter::filter(dvwx, dwwx_d, Dnm4);
	vpImageFilter::filter(dvwy, dwwy_a, Dnm1); vpImageFilter::filter(dvwy, dwwy_h, Dnm2); vpImageFilter::filter(dvwy, dwwy_v, Dnm3); vpImageFilter::filter(dvwy, dwwy_d, Dnm4);
	vpImageFilter::filter(dvwz, dwwz_a, Dnm1); vpImageFilter::filter(dvwz, dwwz_h, Dnm2); vpImageFilter::filter(dvwz, dwwz_v, Dnm3); vpImageFilter::filter(dvwz, dwwz_d, Dnm4);
}

// Hermite-informed heteroscedastic residual normalization.
//
// A plain M-estimator (Tukey) judges every pixel's residual against one
// global scale (its MAD over the whole image). That is blind to the fact
// that the *expected* size of a photometric residual is not uniform: on a
// strongly textured/edge pixel, a sub-pixel misalignment naturally produces
// a large intensity swing even with no occlusion, while the same raw
// residual on a flat, low-texture pixel is much more surprising and much
// more likely to be a genuine outlier (occlusion, specularity).
//
// w_h/w_v/w_d are the multi-scale Hermite-filtered responses of the current
// image I already computed by Ihermite() at sigma2/sigma3/sigma4 (w_a, at
// the finest scale sigma1, is left out as it stays close to raw intensity
// and adds little discriminative structure). Their combined magnitude is
// used as a per-pixel local structure-energy estimate structG, normalized
// to be ~1 on average. Each residual is then rescaled by structG before
// being handed to the M-estimator, so residuals on high-structure pixels
// are shrunk (judged less extreme) and residuals on flat pixels are
// amplified (judged more extreme) relative to the plain, unnormalized
// approach used previously.
//
// [P1] Layout assumed: `error` stacks the four scales scale by scale over the
// nbIn = 66000 interior pixels, row c * nbIn + k holding scale c at pixel
// (bord + k / wIn, bord + k % wIn). The [P1] layout check in init() tests this;
// any other dimension of `error` stops the run (see the test below).
void computeHermiteNormalizedResidual(const vpColVector &error, vpColVector &structG, vpColVector &error_n)
{
	const unsigned int hIn = I.getHeight() - 2 * bord;   // 220
	const unsigned int wIn = I.getWidth() - 2 * bord;   // 300
	const unsigned int nbIn = hIn * wIn;                  // 66000

	error_n = error;

	// [P1] Point 1, step 4: any layout other than 4 scales x nbIn positions stops the
	// run, instead of silently falling back to the raw residual (that is, to Variant 2)
	if (nbIn == 0 || error.getRows() != 4 * nbIn) {
		std::cerr << "### [P1] STOP: dim(error) = " << error.getRows()
			<< ", expected 4 x " << nbIn << std::endl;
		exit(EXIT_FAILURE);
	}

	const unsigned int nbCh = error.getRows() / nbIn;     // 4

										// Per-pixel structure energy over the SAME interior region the feature
										// uses: feature element k of a channel is image pixel
										// (bord + k / wIn, bord + k % wIn).
	structG.resize(nbIn);
	double sumG = 0.0;
	for (unsigned int k = 0; k < nbIn; k++) {
		const unsigned int i = bord + k / wIn;
		const unsigned int j = bord + k % wIn;
		// [P1] Structure measure, selected by P1_G_FIRST_ORDER at the top of this file:
		// 1 = first-order responses g10_k, g01_k (k = 2, 3, 4), equations (4.10)-(4.11);
		// 0 = summed kernels w_h, w_v, w_d, the measure reported as rejected in Section 4.4.4.
#if P1_G_FIRST_ORDER
		structG[k] = std::sqrt(g10_2[i][j] * g10_2[i][j] + g01_2[i][j] * g01_2[i][j]
			+ g10_3[i][j] * g10_3[i][j] + g01_3[i][j] * g01_3[i][j]
			+ g10_4[i][j] * g10_4[i][j] + g01_4[i][j] * g01_4[i][j]);
#else
		structG[k] = std::sqrt(w_h[i][j] * w_h[i][j] + w_v[i][j] * w_v[i][j] + w_d[i][j] * w_d[i][j]);
#endif
		sumG += structG[k];
	}


	double Gmean = sumG / nbIn;
	if (Gmean < 1e-12) Gmean = 1e-12;

	// One scale factor per pixel, applied to all four stacked channels.
	for (unsigned int k = 0; k < nbIn; k++) {
		double Gbar = structG[k] / Gmean;   // ~1 on average
		if (Gbar < 0.1) Gbar = 0.1;         // cap amplification in flat regions
		for (unsigned int c = 0; c < nbCh; c++) {
			error_n[c * nbIn + k] = error[c * nbIn + k] / Gbar;
		}
	}
}

void HermiteDerivKernels()
{
	G10s2 = 0; G01s2 = 0; G10s3 = 0; G01s3 = 0; G10s4 = 0; G01s4 = 0;

	for (int i = 0; i < kersize; i++) {
		for (int j = 0; j < kersize; j++) {
			double x = j - ((kersize - 1) / 2.0);
			double y = ((kersize - 1) / 2.0) - i;

			G10s2[i][j] = dnFunction(1, x, sigma2) * dnFunction(0, y, sigma2);
			G01s2[i][j] = dnFunction(0, x, sigma2) * dnFunction(1, y, sigma2);
			G10s3[i][j] = dnFunction(1, x, sigma3) * dnFunction(0, y, sigma3);
			G01s3[i][j] = dnFunction(0, x, sigma3) * dnFunction(1, y, sigma3);
			G10s4[i][j] = dnFunction(1, x, sigma4) * dnFunction(0, y, sigma4);
			G01s4[i][j] = dnFunction(0, x, sigma4) * dnFunction(1, y, sigma4);
		}
	}

	// Sanity check. D_1 is odd, so every one of these sums must vanish to
	// rounding. If any prints order 1 rather than order 1e-17, the kernel
	// indexing is wrong and the gate will be no better than before.
	double s2 = 0, s3 = 0, s4 = 0;
	for (int i = 0; i < kersize; i++)
		for (int j = 0; j < kersize; j++) {
			s2 += G10s2[i][j]; s3 += G10s3[i][j]; s4 += G10s4[i][j];
		}
	std::cout << "### sum(G10) per scale = " << s2 << "  " << s3 << "  " << s4
		<< "   (must be ~1e-17)" << std::endl;
}

void saveMaps(const vpColVector &w, const vpColVector &structG,
	int iterNum, const std::string &tag)
{
	const unsigned int wIn = I.getWidth() - 2 * bord;   // 300
	const unsigned int hIn = I.getHeight() - 2 * bord;   // 220
	const unsigned int nbIn = hIn * wIn;                  // 66000

	if (nbIn == 0 || w.getRows() % nbIn != 0) return;
	const unsigned int nbCh = w.getRows() / nbIn;         // 4

	const std::string suffix = "_" + tag + "_" + std::to_string(iterNum) + ".pgm";

	// ---- weight map: mean weight over the four scales, 0..255 ----------
	// Border pixels carry no measurement; mid-grey marks them as "no data"
	// so they are not mistaken for rejections.
	vpImage<unsigned char> Iw(I.getHeight(), I.getWidth(), 128);
	for (unsigned int k = 0; k < nbIn; k++) {
		double m = 0.0;
		for (unsigned int c = 0; c < nbCh; c++) m += w[c * nbIn + k];
		m /= nbCh;
		if (m < 0.0) m = 0.0;
		if (m > 1.0) m = 1.0;
		Iw[bord + k / wIn][bord + k % wIn] = (unsigned char)(255.0 * m + 0.5);
	}
	vpImageIo::write(Iw, "wmap" + suffix);

	// ---- structure map: G(p), scaled so 3 x mean saturates -------------
	// Normalizing by the maximum would let a handful of bright pixels wash
	// the whole map out; three times the mean keeps the mid-tones visible.
	if (structG.getRows() == nbIn) {
		double sum = 0.0;
		for (unsigned int k = 0; k < nbIn; k++) sum += structG[k];
		double scale = 3.0 * sum / nbIn;
		if (scale < 1e-12) scale = 1e-12;

		vpImage<unsigned char> Ig(I.getHeight(), I.getWidth(), 0);
		for (unsigned int k = 0; k < nbIn; k++) {
			double g = 255.0 * structG[k] / scale;
			if (g > 255.0) g = 255.0;
			if (g < 0.0) g = 0.0;
			Ig[bord + k / wIn][bord + k % wIn] = (unsigned char)(g + 0.5);
		}
		vpImageIo::write(Ig, "gmap" + suffix);
	}
}


void
init_visp_plot(vpPlot& ViSP_plot) {
	/* -------------------------------------
	* Initialize ViSP Plotting
	* -------------------------------------
	*/
	const unsigned int NbGraphs = 4;                                // No. of graphs
	const unsigned int NbCurves_in_graph[NbGraphs] = { 6,6,6,6 };       // Curves in each graph
	ViSP_plot.init(NbGraphs, 700, 800, 10, 10, "Visual Servoing results...");
	vpColor Colors[6] = { \
		// Colour for s1, s2, s3,  in 1st plot
		vpColor::purple, vpColor::green, vpColor::red, \
		vpColor::orange, vpColor::cyan,vpColor::blue
	};
	for (unsigned int p = 0; p<NbGraphs; p++) {
		ViSP_plot.initGraph(p, NbCurves_in_graph[p]);
		for (unsigned int c = 0; c<NbCurves_in_graph[p]; c++)
			ViSP_plot.setColor(p, c, Colors[c]);
		
	}
	
	
	// [FIGSTYLE] Legends and axis names of the plot window, as in the figures of
	// the thesis; titles left empty. Display only: the computation is unchanged.
	ViSP_plot.setTitle(0, "");
	ViSP_plot.setUnitY(0, "v(m/s),w(rad/s)");
	ViSP_plot.setUnitX(0, "iteration");
	ViSP_plot.setGraphThickness(0, 2);
	ViSP_plot.setGridThickness(0, 1);
	ViSP_plot.setLegend(0, 0, "vx");
	ViSP_plot.setLegend(0, 1, "vy");
	ViSP_plot.setLegend(0, 2, "vz");
	ViSP_plot.setLegend(0, 3, "wx");
	ViSP_plot.setLegend(0, 4, "wy");
	ViSP_plot.setLegend(0, 5, "wz");
	ViSP_plot.setTitle(1, "");
	ViSP_plot.setUnitY(1, "d(m),dr(rad)");
	ViSP_plot.setUnitX(1, "iteration");
	ViSP_plot.setGraphThickness(1, 2);
	ViSP_plot.setGridThickness(1, 1);
	ViSP_plot.setLegend(1, 0, "dx");
	ViSP_plot.setLegend(1, 1, "dy");
	ViSP_plot.setLegend(1, 2, "dz");
	ViSP_plot.setLegend(1, 3, "drx");
	ViSP_plot.setLegend(1, 4, "dry");
	ViSP_plot.setLegend(1, 5, "drz");
	ViSP_plot.setTitle(2, "");
	ViSP_plot.setUnitX(2, "iteration");
	ViSP_plot.setGraphThickness(2, 2);
	ViSP_plot.setGridThickness(2, 1);
	ViSP_plot.setLegend(2, 5, "||e||^2");
	
	
	
}
