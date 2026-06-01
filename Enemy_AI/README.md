## Enemy AI 
What even is this directory and what is it's point? Well, here I try to create the enemy AI and store it.
## Structure 
- **Model** <- Contains models for the network
- **Data** <- Contains data for specific enemy 
- **Checker** <- Contains checking files for specific enemy
- **Network** <- Contains all files needed to run and train the network 
## How does the network work 
When running main.cpp we input on which enemy we want to perform the action and then select the action from: 
1. **Training**: Runs the training by selecting random position and HP state and running it through the model and cofirming based on data and checker file output
2. **Manual testing**: Runs the AI manually and trains based on your input unless told not to 
3. **Creating new enemy**: Guides you through a process of creating an enemyu
