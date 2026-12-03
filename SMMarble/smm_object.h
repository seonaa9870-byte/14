//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/
typedef enum smmNode {
    SMMNODE_TYPE_LECTURE = 0,
    SMMNODE_TYPE_RESTAURANT,
    SMMNODE_TYPE_LABORATORY,
    SMMNODE_TYPE_HOME,
    SMMNODE_TYPE_EXPERIMENT,
    SMMNODE_TYPE_FOODCHANCE,
    SMMNODE_TYPE_FESTIVAL,
    SMMNODE_TYPE_NUM            //number of node types (not a real type)
} smmNode_e;


/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/
typedef enum smmGrade {
    SMMGRADE_Ap = 0,
    SMMGRADE_A0,
    SMMGRADE_Am,
    SMMGRADE_Bp,
    SMMGRADE_B0,
    SMMGRADE_Bm,
    SMMGRADE_Cp,
    SMMGRADE_C0,
    SMMGRADE_Cm,
    SMMGRADE_NUM                //number of grades (not a real grade)
} smmGrade_e;



//object generation (all objects are handled as opaque void* outside of smm_object.c)
void* smmObj_genNode(char* name, int type, int credit, int energy);     //board node
void* smmObj_genFoodCard(char* name, int energy);                       //food card
void* smmObj_genFestCard(char* name);                                   //festival card
void* smmObj_genGrade(char* lectureName, int credit, smmGrade_e grade); //grade history record

//member retrieving
char* smmObj_getName(void* obj);
int smmObj_getType(void* obj);              //node type
int smmObj_getCredit(void* obj);
int smmObj_getEnergy(void* obj);
smmGrade_e smmObj_getGrade(void* obj);

//element to string
char* smmObj_getNodeName(smmNode_e type);
char* smmObj_getGradeName(smmGrade_e grade);


#endif /* smm_object_h */
