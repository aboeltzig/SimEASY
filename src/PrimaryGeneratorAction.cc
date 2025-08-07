
#include "PrimaryGeneratorAction.hh"
#include "G4Gamma.hh"
#include "G4Event.hh"
#include "Levels.hh"
#include "readlevels.hh"
#include "CLHEP/Random/RandGeneral.h"
#include "G4SystemOfUnits.hh"

//Randomization
#include "Randomize.hh"
#include "G4RandomDirection.hh"
//PrimaryGeneratorAction
#include "G4VUserPrimaryGeneratorAction.hh"
//Defining Primary vertex
#include "G4PrimaryVertex.hh"
//Handling event user information
#include "UserEventInformation.hh"
#include <G4ParticleTable.hh>
#include <G4IonTable.hh>
#include <stdio.h>
#include <random>
#include <vector>
#include <string>
#include <fstream>


PrimaryGeneratorAction::PrimaryGeneratorAction(levelvec* l, DataBin* ) : G4VUserPrimaryGeneratorAction(), particleGun(nullptr), Ed(new G4double[1])
{
    levels = l;
    firstExcitedEnergy = levels->at(levels->size()-2).getEnergy();
    //G4int nofParticles = 1;
    
    //Instantiate Primary generator
    particleGun = new G4ParticleGun(/*nofParticles*/);
    
    G4ParticleTable* particleTable = G4ParticleTable::GetParticleTable();
    G4ParticleDefinition* particle = particleTable->FindParticle("gamma");
    particleGun->SetParticleDefinition(particle);
    
    // Set a default value
    particleGun->SetParticlePosition(G4ThreeVector(0.,0.,0.));
    particleGun->SetParticleEnergy(4000*CLHEP::keV);
    particleGun->SetParticleMomentumDirection(G4RandomDirection());

    Ed[0] = 1.0 * MeV;
    
    if(levels){
        
        for (unsigned long i = 0; i < levels->size(); ++i) {
            G4cout << i << " Energy: " << levels->at(i).getEnergy() << G4endl;
        }
    }
    else{
        
       G4cout << "Error: levels vector is null!" << G4endl;
    }
}
    
PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
    delete particleGun;
    delete[] Ed; // delete the array
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* anEvent)
{
    // !!!!!!!!!!!!!!!!!!!!!
    // ! DEBUGGING VERSION !
    // !!!!!!!!!!!!!!!!!!!!!
    //
    // simulates single 60Co nuclide (to follow its decay)
    // this completely ignores the provided level scheme!

    auto* eventInfo = new UserEventInformation();
    anEvent->SetUserInformation(eventInfo);
    
    static bool initializedParticleGun = false;
    if (!initializedParticleGun)
    {
    	// Get particle definition for 60Co and assign to particle gun
    	{
	        const G4int Z = 27;
	        const G4int A = 60;
	        const G4double charge = 0.0 * eplus;
            const G4double Ex = 0.0;
        
    	    G4ParticleDefinition *ion = G4IonTable::GetIonTable()->GetIon(Z, A, Ex);
    	    particleGun->SetParticleDefinition(ion);
    	    particleGun->SetParticleCharge(charge);
	    }
	    
	    // nuclide is generated at rest
        particleGun->SetParticleEnergy(0);
        
        // we only need to set the particle type once
        initializedParticleGun = true;
    }
    
    // set to true if the position of 60Co should be sampled in a cylinder
    // set to false to always generate in the same position
    const bool extendedSource = false;
    //
    if (extendedSource)
    {
        // Randomise the particle position 
        // Z-position in the gas target (beam axis)
        G4double eventZ = m_length * ( G4UniformRand() - 0.5 );

        // X and Y positions in the gas target (analogous to beam spot size)
        G4double eventX = 0;
        G4double eventY = 0;
        do
        {
            eventX = m_radius * (2*G4UniformRand() - 1);
            eventY = m_radius * (2*G4UniformRand() - 1);
        }
        while (eventX*eventX + eventY*eventY > m_radius*m_radius);
        
        const G4ThreeVector particlePosition = m_center + G4ThreeVector(eventX, eventY, eventZ);
        
        // set position in gun
        particleGun->SetParticlePosition(particlePosition);
    }
    else
    {
        // point source at m_center
        particleGun->SetParticlePosition(m_center);
    }
    
    // generate the primary vertex for this event
    particleGun->GeneratePrimaryVertex(anEvent);
    
    // save primary particle data in UserEventInformation
    {
        ParticleInfo info;
            info.energy = particleGun->GetParticleEnergy();
            info.position = particleGun->GetParticlePosition();
            info.direction = particleGun->GetParticleMomentumDirection();
            info.id = GenerateUniqueID();
        eventInfo->AddParticle(info);
    }
}

/*
void PrimaryGeneratorAction::GeneratePrimaryGamma(G4int ID,  G4ThreeVector position, double Energy, G4Event* Event)
{
    G4PrimaryVertex* primaryVertex = nullptr;

    //Set the vertex properties
    particleGun->SetParticlePosition(position);
    particleGun->SetParticleEnergy(Energy*CLHEP::keV);
    particleGun->SetParticleMomentumDirection(G4RandomDirection());

    G4cout << "Primary gamma energy = " << Energy*CLHEP::keV << " keV" << G4endl;

    //Generate Primary Vertex
    particleGun->GeneratePrimaryVertex(Event);

    //Print additional particle properties
    //const auto particleDefinition = particleGun->GetParticleDefinition();
    //G4cout << "Particle Definition: " << particleDefinition->GetParticleName() << G4endl;

    primaryVertex = Event->GetPrimaryVertex();
    const G4int nPrimaries = primaryVertex->GetNumberOfParticle();
    // G4cout << "number of particles " << nPrimaries << G4endl;

    const auto primaryParticle = primaryVertex->GetPrimary();

    G4cout << "Primary gamma energy saved to the root file = " << primaryParticle->GetKineticEnergy() << " keV" << G4endl;
    
    //Event->SetUserInformation(new UserEventInformation(primaryParticle->GetKineticEnergy(),
                                                        primaryVertex->GetPosition(),
                                                        primaryParticle->GetMomentum()
                                                    ));

}
*/

void PrimaryGeneratorAction::GenerateGamma(G4int ID,  G4ThreeVector position, double Energy, G4Event* Event, UserEventInformation *eventInfo)
{
    //Set the vertex properties
    particleGun->SetParticlePosition(position);
    particleGun->SetParticleEnergy(Energy*CLHEP::keV);
    particleGun->SetParticleMomentumDirection(G4RandomDirection());

    //G4cout << "Primary gamma energy = " << Energy*CLHEP::keV << " keV" << G4endl;
    //G4cout << "Primary gamma energy saved to the root file = " << particleGun->GetParticleEnergy() << " keV" << G4endl;

    //Generate Primary Vertex
    particleGun->GeneratePrimaryVertex(Event);

    ParticleInfo info;
    info.energy = particleGun->GetParticleEnergy();
    info.position = particleGun->GetParticlePosition();
    info.direction = particleGun->GetParticleMomentumDirection();
    info.id = ID;
    eventInfo->AddParticle(info);
}

G4int PrimaryGeneratorAction::GenerateUniqueID()
{
    static G4int id = 0;
    return id++;
}
