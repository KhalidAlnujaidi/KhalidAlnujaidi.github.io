// Altered from FluidX3D (https://github.com/ProjectPhysX/FluidX3D, Dr. Moritz Lehmann; non-commercial licence). This file replaces src/setup.cpp.
// A small wind tunnel. Reads jobs from $AIR_JOBS, one per line: name map cells_across angle_deg spin seconds_in_diameters. Appends mean forces to $AIR_OUT.
// Wind blows along +y, z is up. Angle: front edge raised by this much. Spin: surface speed / wind speed, about a sideways axis (the solid lies across the wind).
#include "setup.hpp"
#include <sstream>
void main_setup() {
	std::ifstream jobs(getenv("AIR_JOBS")); string line;
	while(std::getline(jobs, line)) {
		std::istringstream in(line); string name, stl; float D, deg, spin, T; if(!(in>>name>>stl>>D>>deg>>spin>>T)) continue;
		const float u=0.08f, Re=20000.0f; const uint3 N(to_uint(4.0f*D), to_uint(6.0f*D), to_uint(4.0f*D));
		LBM lbm(N, units.nu_from_Re(Re, D, u));
		const float3 c(0.5f*(float)N.x+0.137f, 2.0f*D+0.291f, 0.5f*(float)N.z+0.219f); // off the grid lines: rays through a vertex upset the voxelizer
		std::vector<char> map(320000); std::ifstream(stl, std::ios::binary).read(map.data(), 320000);
		// The solid's own axis: tilted back by the angle, or lying across the wind when it spins like a ball with backspin.
		const float al=radians(deg), h=0.5f*D; const float3 ax = spin!=0.0f ? float3(1.0f, 0.0f, 0.0f) : float3(0.0f, sinf(al), cosf(al)); const float w=spin*u/h;
		const uint Nx=lbm.get_Nx(), Ny=lbm.get_Ny(), Nz=lbm.get_Nz(); ulong solid = 0ull;
		for(ulong n=0ull; n<lbm.get_N(); n++) { uint x=0u, y=0u, z=0u; lbm.coordinates(n, x, y, z);
			const float3 p = float3((float)x, (float)y, (float)z)-c; const float zz=dot(p, ax), rr=sqrtf(fmax(dot(p, p)-zz*zz, 0.0f)); const int i=(int)(rr/h/0.004f), j=(int)((zz/h+1.6f)/0.004f);
			if(i<400&&j>=0&&j<800&&map[j*400+i]) { lbm.flags[n] = TYPE_S|TYPE_X; solid++; lbm.u.y[n] = w*p.z; lbm.u.z[n] = -w*p.y; continue; } // top of the solid moves with the wind: backspin
			lbm.u.y[n] = u; if(x==0u||x==Nx-1u||y==0u||y==Ny-1u||z==0u||z==Nz-1u) lbm.flags[n] = TYPE_E; }
		// Fill cells no outside air can reach. Air trapped in them bounces to and fro every step and shows up as a false force.
		std::vector<char> open(lbm.get_N(), 0); std::vector<ulong> todo(1, 0ull); open[0] = 1; ulong pockets = 0ull; const ulong sx=1ull, sy=(ulong)Nx, sz=(ulong)Nx*(ulong)Ny;
		while(!todo.empty()) { const ulong n=todo.back(); todo.pop_back(); uint x=0u, y=0u, z=0u; lbm.coordinates(n, x, y, z); auto go=[&](bool ok, ulong m) { if(ok&&!open[m]&&!(lbm.flags[m]&TYPE_S)) { open[m]=1; todo.push_back(m); } };
			go(x>0u, n-sx); go(x+1u<Nx, n+sx); go(y>0u, n-sy); go(y+1u<Ny, n+sy); go(z>0u, n-sz); go(z+1u<Nz, n+sz); }
		for(ulong n=0ull; n<lbm.get_N(); n++) if(!open[n]&&!(lbm.flags[n]&TYPE_S)) { uint x=0u, y=0u, z=0u; lbm.coordinates(n, x, y, z); lbm.flags[n]=TYPE_S|TYPE_X; lbm.u.y[n]=w*((float)z-c.z); lbm.u.z[n]=-w*((float)y-c.y); pockets++; }
		const ulong steps=(ulong)(T*D/u), from=steps*2ull/5ull, dt=21ull /* odd, so both beats of the two-step swing are sampled */; lbm.run(0u, steps); lbm.run(from, steps);
		double Fx=0, Fy=0, Fz=0, L1=0, L2=0, Tx=0; uint n=0u; const uint half=(uint)((steps-from)/dt/2ull);
		while(lbm.get_t()<steps) { const float3 f = lbm.object_force(TYPE_S|TYPE_X), t = lbm.object_torque(c, TYPE_S|TYPE_X); Fx+=f.x; Fy+=f.y; Fz+=f.z; Tx+=t.x; (n<half?L1:L2)+=f.z; n++; lbm.run(dt, steps); }
		if(getenv("AIR_LOOK")) { // where is the flow or pressure unreasonable?
			lbm.u.read_from_device(); lbm.rho.read_from_device(); lbm.F.read_from_device(); std::ofstream lk(getenv("AIR_LOOK"), std::ios::app); double um=0, r0=9, r1=0; ulong fast=0, at=0; double big=0, sum=0; ulong nb=0;
			for(ulong n2=0; n2<lbm.get_N(); n2++) { if(lbm.flags[n2]&TYPE_S) { const double f=sqrt(sq(lbm.F.x[n2])+sq(lbm.F.y[n2])+sq(lbm.F.z[n2])); if(f>big) { big=f; at=n2; } sum+=lbm.F.y[n2]; continue; } const double v=sqrt(sq(lbm.u.x[n2])+sq(lbm.u.y[n2])+sq(lbm.u.z[n2]))/u; um=fmax(um, v); fast+=v>2.5; r0=fmin(r0, lbm.rho[n2]); r1=fmax(r1, lbm.rho[n2]); }
			uint x=0,y=0,z=0; lbm.coordinates(at, x, y, z); lk<<name<<" "<<deg<<" solid "<<solid<<" top speed "<<um<<" cells over 2.5x "<<fast<<" density "<<r0<<" "<<r1<<" biggest cell force/dynamic pressure "<<big/(0.5*u*u)<<" at "<<(x-c.x)/D<<" "<<(y-c.y)/D<<" "<<(z-c.z)/D<<" drag now "<<sum/(0.5*u*u*D*D)<<"\n"; }
		const double q=0.5*u*u*D*D; // forces as coefficients on a D x D square; the reader rescales
		std::ofstream out(getenv("AIR_OUT"), std::ios::app); out<<name<<" "<<D<<" "<<deg<<" "<<spin<<" "<<Fy/n/q<<" "<<Fz/n/q<<" "<<Fx/n/q<<" "<<L1/half/q<<" "<<L2/(n-half)/q<<" "<<Tx/n/q/D<<" "<<solid<<" "<<pockets<<"\n"; out.close();
	}
}
