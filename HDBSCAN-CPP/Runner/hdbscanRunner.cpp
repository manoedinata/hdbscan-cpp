#include <stdexcept>
#include "hdbscanRunner.hpp"
#include "hdbscanResult.hpp"
#include "hdbscanParameters.hpp"
#include"../Distance/EuclideanDistance.hpp"
#include"../Distance/ManhattanDistance.hpp"
#include"../HdbscanStar/hdbscanAlgorithm.hpp"
#include"../HdbscanStar/undirectedGraph.hpp"
#include"../HdbscanStar/cluster.hpp"
#include"../HdbscanStar/outlierScore.hpp"

using namespace hdbscanStar;

hdbscanResult hdbscanRunner::run(hdbscanParameters parameters) {
	int numPoints = parameters.dataset.size() != 0 ? parameters.dataset.size() : parameters.distances.size();

	if (parameters.minPoints < 1)
		throw std::invalid_argument("minPoints must be at least 1");

	const std::string& metric = parameters.distanceFunction;
	if (!metric.empty() && metric != "Euclidean" && metric != "Manhattan")
		throw std::invalid_argument("unknown distance metric: " + metric);

	for (const auto& point : parameters.dataset)
		if (point.size() != parameters.dataset[0].size())
			throw std::invalid_argument("all points must have the same number of dimensions");

	for (hdbscanConstraint& constraint : parameters.constraints)
		if (constraint.getPointA() < 0 || constraint.getPointA() >= numPoints ||
			constraint.getPointB() < 0 || constraint.getPointB() >= numPoints)
			throw std::invalid_argument("constraint point index out of range");

	// The MST construction cannot handle an empty data set.
	if (numPoints == 0)
		return hdbscanResult({}, {}, {}, false);

	hdbscanAlgorithm algorithm;
	hdbscanResult result;
	if (parameters.distances.size() == 0) {
		std::vector<std::vector<double>> distances(numPoints);
		for (int i = 0; i < numPoints; i++) {
			distances[i].resize(numPoints);
			//distances[i]=std::vector<double>(numPoints);
			for (int j = 0; j < i; j++) {
				if (parameters.distanceFunction.length() == 0) {
					//Default to Euclidean
					EuclideanDistance EDistance;
					double distance;
					distance = EDistance.computeDistance(parameters.dataset[i], parameters.dataset[j]);
					distances[i][j] = distance;
					distances[j][i] = distance;

				}
				else if (parameters.distanceFunction == "Euclidean") {
					EuclideanDistance EDistance;
					double distance;
					distance = EDistance.computeDistance(parameters.dataset[i], parameters.dataset[j]);
					distances[i][j] = distance;
					distances[j][i] = distance;
				}
				else if (parameters.distanceFunction == "Manhattan") {
					ManhattanDistance MDistance;
					double distance;
					distance = MDistance.computeDistance(parameters.dataset[i], parameters.dataset[j]);
					distances[i][j] = distance;
					distances[j][i] = distance;
				}
			}
		}

		parameters.distances = std::move(distances);
	}

	std::vector <double> coreDistances = algorithm.calculateCoreDistances(
		parameters.distances,
		parameters.minPoints);

	undirectedGraph mst = algorithm.constructMst(
		parameters.distances,
		coreDistances,
		true);
	mst.quicksortByEdgeWeight();

	std::vector<double> pointNoiseLevels(numPoints);
	std::vector<int> pointLastClusters(numPoints);

	std::vector< std::vector <int> > hierarchy;

	std::vector<cluster*> clusters;
	algorithm.computeHierarchyAndClusterTree(
		&mst,
		parameters.minClusterSize,
		parameters.constraints,
		hierarchy,
		pointNoiseLevels,
		pointLastClusters,
		clusters);
	bool infiniteStability = algorithm.propagateTree(clusters);

	std::vector<int> prominentClusters = algorithm.findProminentClusters(clusters, hierarchy, numPoints);
	std::vector<double> membershipProbabilities = algorithm.findMembershipScore(prominentClusters, pointNoiseLevels, clusters);
	std::vector<outlierScore> scores = algorithm.calculateOutlierScores(
		clusters,
		pointNoiseLevels,
		pointLastClusters,
		coreDistances);

	// Allocated by computeHierarchyAndClusterTree; nothing in the result points to them.
	for (cluster* c : clusters)
		delete c;

	return hdbscanResult(prominentClusters, scores, membershipProbabilities,  infiniteStability);
}
