//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type */
#define SMMNODE_TYPE_LECTURE        0   //lecture
#define SMMNODE_TYPE_RESTAURANT     1   //restaurant
#define SMMNODE_TYPE_LABORATORY     2   //laboratory
#define SMMNODE_TYPE_HOME           3   //home
#define SMMNODE_TYPE_GOTOLAB        4   //experiment (go to lab)
#define SMMNODE_TYPE_FOODCHANCE     5   //food chance
#define SMMNODE_TYPE_FESTIVAL       6   //festival

/* grade */
#define SMMNODE_GRADE_APLUS         0
#define SMMNODE_GRADE_AZERO         1
#define SMMNODE_GRADE_AMINU         2
#define SMMNODE_GRADE_BPLUS         3
#define SMMNODE_GRADE_BZERO         4
#define SMMNODE_GRADE_BMINU         5
#define SMMNODE_GRADE_CPLUS         6
#define SMMNODE_GRADE_CZERO         7
#define SMMNODE_GRADE_CMINU         8


//object generation
void* smmObj_genNodeGradeObj(char* name, int type, int credit, int energy, int grade);


//member retrieving
char* smmObj_getNodeGradeName(void* ptr);
int smmObj_getNodeGradeType(void* ptr);
int smmObj_getNodeGradeCredit(void* ptr);
int smmObj_getNodeGradeEnergy(void* ptr);
int smmObj_getNodeGradeGrade(void* ptr);


//element to string
char* smmObj_getNodeName(int type);
char* smmObj_getGradeName(int grade);


#endif /* smm_object_h */
